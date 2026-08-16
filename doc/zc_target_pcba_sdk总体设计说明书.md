# zc_target_pcba_sdk 总体设计说明书

> **文档版本**：v2.0（详细整合版）　**日期**：2026-08-16
> **整合来源**：本文档整合了《需求书.md》《方案设计书.md》《pcba_sdk产品定义说明.md》《PCBA测试SDK实施方案.md》等历史文档，去重后合并为一份详细说明。其中早期草案里的过时设计（POSIX 依赖、`zc_sdk_start()` 阻塞模型等）已在「二十二、历史设计覆盖」中明确标注，以本文档的现行设计为准。

---

## 一、项目概述

### 1.1 项目背景

电子产品量产过程中，PCBA（印刷电路板组件）的功能测试是不可或缺的环节。传统测试方式依赖客户自行开发测试代码，开发周期长、质量参差不齐，且难以与标准化测试治具对接。本项目旨在构建一套完整的 **PCBA 量产测试平台**，由三个相互配合的软件库组成完整测试闭环，大幅降低客户的测试开发成本。

### 1.2 项目定位

**`zc_target_pcba_sdk`（智能测试目标 PCBA 软件工具库）** 是一套专为 PCBA 量产测试场景设计的嵌入式软件 SDK。其核心使命是让被测 PCBA 与测试治具之间形成测试闭环，通过标准化通信协议和模块化驱动框架，实现「一次适配，多 PCBA 通用」的测试能力。

### 1.3 核心设计理念

| 理念 | 说明 |
|------|------|
| **零代码集成** | 客户仅需 3~5 行初始化代码即可完成 SDK 接入 |
| **模块化裁剪** | 通过 menuconfig 按需选配芯片、OS、外设模块，控制 ROM/RAM 占用 |
| **芯片解耦** | mod_comp 层纯软件逻辑，通过统一接口访问底层，换芯片不改上层 |
| **OS 解耦** | 通过函数指针回调 + 零假设 poll 机制，裸机/FreeRTOS/RT-Thread/Linux 统一适配 |
| **GPIO 可配置** | 每款 PCBA 生成独立的外设配置表，GPIO 分配可追溯、可维护 |
| **库文件交付** | 以 .a/.so 形式交付，保护核心知识产权 |

### 1.4 项目目标

| 目标 | 描述 |
|------|------|
| 标准化 | 统一测试框架和通信协议，治具与 PCBA 交互标准化 |
| 零代码 | 客户链接库文件后，仅需少量初始化代码（3~5 行）即可完成测试 |
| 多芯片 | 广泛适配主流 SOC（首期 STM32，后续持续扩展） |
| 多操作系统 | 遵循 C99 标准，适配裸机及主流嵌入式 OS |
| 多接口 | 支持 UART / USB / 以太网 / BLE 等多种治具通信接口 |
| 可交付 | 以库文件（.a / .so）形式交付，保护核心知识产权 |
| 可分析 | 上位机自动统计不良项、对比历史数据、生成可读报告 |

---

## 二、三库体系

### 2.1 三库概述

完整测试闭环由三个相互配合、各自独立开发的软件库组成，本仓库只是其一：

| 子系统 | 名称 | 运行位置 | 职责 |
|--------|------|----------|------|
| 目标板测试软件库 | `zc_target_pcba_sdk` | 客户被测 PCBA | 接收治具指令、驱动板上外设自检、回传结果 |
| 测试治具软件库 | `zc_fixture_sdk` | 我方治具主控 | 驱动治具硬件（顶针探针、电压电流检测、供电控制），发指令、采集结果上传 |
| 上位机软件库 | `zc_host_sdk` | PC（Windows/Linux/macOS） | 测试流程控制、实时数据、历史对比、报告生成 |

三库通过 **ZC-Proto 帧协议** 串联：

```
┌─────────────────────────────────────────────────────────────┐
│                    zc_host_sdk（上位机）                      │
│  跨平台 PC 软件：测试流程控制 / 实时数据 / 历史对比 / 报告    │
└─────────────────────────┬───────────────────────────────────┘
                          │ USB / 以太网
┌─────────────────────────▼───────────────────────────────────┐
│                    zc_fixture_sdk（治具）                     │
│  治具主控固件：发送测试命令 / 采集结果 / 控制顶针探针         │
└─────────────────────────┬───────────────────────────────────┘
                          │ UART（主）/ USB / ETH / BLE
                          │ ZC-Proto 帧协议
┌─────────────────────────▼───────────────────────────────────┐
│              zc_target_pcba_sdk（被测 PCBA）                  │
│  本 SDK：接收命令 → 执行测试 → 返回结果                      │
└─────────────────────────────────────────────────────────────┘
```

### 2.2 两条通信链路

- **治具 ↔ 被测 PCBA**：帧协议（「执行测试项 #N」→ 结果），本仓库直接负责；
- **上位机 ↔ 治具**：流程/批次管理协议（「跑完整测试序列」「导出批次报告」），语义层级不同，独立设计。

### 2.3 上位机的产品定位

上位机是给客户用的**正式产品**（不是内部调试工具）。客户购买测试服务后，日常在产线上通过上位机操作治具、查看结果，因此其易用性、报告可读性、历史数据可追溯性与被测板 SDK 同等重要，不能当「以后再补」的附属品。

---

## 三、核心设计挑战（架构的出发点）

1. **运行环境未知**：客户固件可能是裸机大循环、任意 RTOS（RT-Thread/FreeRTOS/uC-OS/Zephyr）甚至 Linux。SDK 必须能嵌入任意环境，不能假设独占 CPU/调度权。

2. **外设驱动复用未知**：希望复用客户程序里已跑通的外设驱动（保持精简、避免与客户驱动冲突），但客户驱动接口风格千差万别，无法预先穷举统一适配。

> 两个挑战分别催生第四节的「零假设运行模型」和「接口契约 Port Adapter」。

---

## 四、架构原则

### 4.1 零假设运行模型（应对「运行环境未知」）

**静态库对目标程序运行模型「零假设」，只暴露一个 OS 无关入口：**

```c
void zc_test_service_poll(uint32_t now_ms);
```

客户在大循环或某 RTOS 任务里周期调用即可。SDK 内部用状态机 + 非阻塞方式驱动软实时测试逻辑，**绝不自己创建线程、不假设任何 OS 服务**。

- 这是唯一「必需契约」；
- 硬实时测试项（如电机 FOC 20kHz 电流环）走**硬件中断**（ADC 注入中断、定时器捕获中断），与 OS 无关；
- 治具通信抽象为「发一包/收一包字节」的最小传输契约，具体走 UART/USB CDC/网络，核心逻辑不绑定传输方式；
- 早期规划的 `sw_fwk/`（OS 抽象层）**不是必需路径，是可选的加速能力**（现已从代码中移除，此设计决策保留）：当客户环境有 RTOS 且愿意让出任务槽位时，可用薄适配让 SDK 自起任务；默认永远是客户主动调 `poll()`。

### 4.2 接口契约 Port Adapter（应对「驱动复用未知」）

既然覆盖不了所有客户驱动写法，就把适配**下放给每个具体项目**：定义极简「外设访问契约」，由项目工程师针对客户程序手写桥接实现：

```c
typedef struct {
    int (*gpio_write)(uint32_t pin_id, uint8_t level);
    int (*gpio_read)(uint32_t pin_id, uint8_t *level);
    int (*i2c_transfer)(uint8_t bus_id, uint8_t dev_addr,
                        const uint8_t *tx, uint16_t tx_len,
                        uint8_t *rx, uint16_t rx_len, uint32_t timeout_ms);
    /* ... spi / pwm / adc / uart 等，每类外设一个子结构体，可整组填 NULL */
} zc_port_ops_t;
```

- 契约语义化、与芯片/驱动风格无关；
- 桥接代码调用客户已有驱动，**复用而非重写**；
- 底层驱动初始化是客户程序自己的职责，SDK 拿到的是「已初始化、可直接调用」的函数。

### 4.3 配置驱动适配（GPIO 配置方案）

每个客户的 PCBA 的 GPIO 分配、外设参数都不一样，设计原则是通过配置适配而非改代码：

- 每款 PCBA 一份 `board_config.h`：宏定义引脚、定时器通道、ADC 通道、判定阈值；
- `board_app.c` 把宏填进各模块 `zc_*_cfg_t` 完成接线；
- 修改后用 `tools/gen_board_config_table.py` 生成 `board_config.md` 存档，可追溯、可维护。

**GPIO 配置方式决策**（历史决策记录）：

| 方案 | 结论 | 理由 |
|------|:----:|------|
| 纯 menuconfig | ❌ | 引脚定义太多，menuconfig 操作繁琐 |
| 纯 Python 脚本 | ❌ | 脱离现有 Kconfig 体系，需额外维护 |
| **menuconfig + Python 生成** | **✅** | menuconfig 选 PCBA 型号，Python 自动生成配置表，兼顾统一入口和灵活性 |

### 4.4 测试项注册表 + 统一协议

每种测试能力注册为一个测试项（统一 ID + 执行函数签名 + 结果格式），治具协议设计成通用的「**执行测试项 #N，带参数**」，协议不绑死具体测试类型；新增测试项只加 ID，不改协议。

---

## 五、程序框架（分层架构）

### 5.1 目录总览

```
zc_target_pcba_sdk/
├── user/                 # 客户应用入口 + board/ 板级配置与接线
├── test_svc/             # 测试服务核心（规划中）：poll/契约/注册表/协议
├── mod_comp/             # 外设测试逻辑（69 组件，11 类）
├── soc_chip/             # 芯片驱动：soc_perip 契约 + 各厂商 drv + HAL
├── build_script/         # SCons 编译系统 + Kconfig 工具
├── tools/                # 生成器/配置表生成等工具脚本
├── Kconfig / SConstruct / zc_config.py   # 配置驱动编译入口
└── include/              # 公共头（版本号等）
```

### 5.2 分层架构图

```
┌──────────────────────────────────────────────────────────────┐
│  客户固件：main/大循环/RTOS任务                                │
│   ① zc_test_service_init()                                    │
│   ② zc_test_service_register_port(&ops)  ← 复用客户驱动(桥接)  │
│   ③ while(1){ zc_test_service_poll(now_ms); }                 │
├──────────────────────────────────────────────────────────────┤
│  test_svc 测试服务核心（状态机 + 协议 + 测试项注册表）           │
│    只认 zc_port_ops_t 一层契约                                 │
├──────────────────────────────────────────────────────────────┤
│  mod_comp 外设测试组件（69 个 · 11 类 · A/B/C 模板）            │
│  Audio Input Media Motor Network Sensor                        │
│  SOC_Peripheral Store Power Actuator                           │
├──────────────────────────────────────────────────────────────┤
│  soc_chip：zc_*_api.h 契约 + 各厂商 drv_*.c + HAL 库           │
├──────────────────────────────────────────────────────────────┤
│  硬件（PCBA：主芯片 + 板上外设）                                 │
└──────────────────────────────────────────────────────────────┘
```

### 5.3 各层职责

| 层 | 目录 | 职责 | 状态 |
|---|---|---|---|
| 客户应用 | `user/` | 程序入口 + 板级配置接线 | 可用（示例） |
| 测试服务核心 | `test_svc/` | poll、zc_port_ops_t、测试项注册表、协议 | **规划中，未实现** |
| 模块组件 | `mod_comp/` | 每类外设一个测试组件 | 69 组件框架，5 个精修 |
| 软件框架 | （已移除） | OS/裸机抽象（可选加速）——设计保留，需要时重建 | — |
| 芯片驱动 | `soc_chip/` | 统一契约 + 各厂商驱动 + HAL | 契约就绪，驱动部分完成 |
| 编译系统 | `build_script/` 等 | 配置驱动编译 | 完善 |

---

## 六、关键机制

### 6.1 统一外设 API 契约（芯片解耦）

`soc_chip/soc_perip/include/` 下是全厂商通用、芯片无关的语义化接口：`zc_gpio_api.h`、`zc_i2c_api.h`、`zc_spi_api.h`、`zc_uart_api.h`、`zc_pwm_api.h`、`zc_adc_api.h`、`zc_dac_api.h`、`zc_i2s_api.h`、`zc_can_api.h`、`zc_usb_api.h`、`zc_sdio_api.h`、`zc_lcd_api.h`、`zc_timer_api.h`、`zc_pin_def.h`。

- **扁平函数风格**（`zc_xxx_func`），不引入 fd/handle 模型（零 ROM 开销、可读性好）；
- **纯 C 头文件**（只 `#include <stdint.h>`），不引用任何厂商 HAL；
- `zc_pin_def.h` 统一引脚编码 `ZC_PIN(port, pin)`。

### 6.2 三层驱动架构（soc_chip 内部）

```
第1层 统一 API 头文件层  soc_perip/include/        所有厂商共用
第2层 芯片驱动实现层     {arch}/{vendor}/{family}/drv/drv_xxx.c   每家独立
第3层 厂商 HAL 库        {arch}/{vendor}/{family}/hal/            官方库
```

同厂商家族内 `#if` 宏模板化复用，跨厂商独立；换芯片只换第 2、3 层，`mod_comp` 一行不改。

### 6.3 编译系统（配置驱动）

```
menuconfig → .config → scons → zc_config.py::loader_config()
           → 生成 zc_config.h → 解析宏 → 确定工具链
           → SConstruct 收集 SConscript → DoBuilding() 编译链接
```

根 `Kconfig` 聚合 5 域（user/soc_chip/mod_comp/lib/tools）；`zc_config.py` 维护 CPU 架构映射、工具链、编译标志；`building.py` 实现按宏裁剪编译；可导出 Keil/IAR/CMake 等 IDE 工程。

### 6.4 mod_comp 组件规范

`mod_comp/` 是外设测试逻辑层，69 组件、11 类，统一三类模板：

| 模板 | 形态 | 适用 |
|---|---|---|
| A 传感器 | init + read + self_test | 传感器/输入/计量 |
| B 执行器 | init + enable/disable + self_test | 电机/执行器/音频输出 |
| C 接口 | `<dev>_selftest(cfg, rep)` | 片上接口/通信/存储 |

统一约定：纯软件逻辑（只 include `zc_*_api.h`）、配置外置（零硬编码阈值）、统一返回 `report.code + step + 良品数据`、执行器末尾安全关断、`self_test` 返回 0/-1 只表流程成败；由 `tools/gen_mod_comp.py` 数据驱动批量生成。

### 6.5 配置驱动 GPIO 适配

引脚/参数以 `board_config.h` 宏沉淀 → `board_app.c` 填组件 cfg 接线 → `gen_board_config_table.py` 生成 `board_config.md` 存档。换板子从「改代码」变成「改配置 + 重新生成」。

### 6.6 运行时机制：时间基准、延时与治具协同时序

这是「OS 相关点」与「协同测试轮询/延时」的集中说明——SDK 核心逻辑 OS 无关，但以下三类运行时问题必须显式处理：

**① 时间基准（唯一由调用者提供的运行时输入）**

`poll(now_ms)` 的 `now_ms` 由调用者传入，SDK 不自己维护时钟、不依赖任何 OS 的 tick：
- 裸机：传 SysTick 毫秒计数值；
- RTOS：传 `xTaskGetTickCount() * portTICK_PERIOD_MS` 或 `rt_tick_get()` 换算值。

**② 延时（按场景分两类）**

| 场景 | 方式 | 落点 |
|---|---|---|
| 器件自身时序延时（传感器转换、电机电流稳定） | 阻塞延时 `zc_delay_ms/us` 或延时回调注入 | 契约 `zc_timer_api.h`；电机 `step_delay` 回调 |
| 软实时逻辑的非阻塞等待 | 状态机 + `now_ms` 时间戳比较，不阻塞 | `test_svc` 内部 |

测试模式是「独占」的（客户在 `on_enter_test_mode` 暂停业务、让出 CPU），故阻塞延时在测试场景可接受；若想不占 CPU，可在 RTOS 移植层把 `zc_delay_ms` 重定义为 `vTaskDelay`/`rt_thread_mdelay`，SDK 核心无需改。

**③ 治具协同时序（外设动作后的反馈采集）**

协同测试闭环：治具发 `RUN_ITEM` → 被测板 `self_test` **驱动外设并保持激励** → 治具在保持窗口内采集反馈 → 被测板返回结果。关键契约是「**激励保持时长**」（蜂鸣器 `drive_ms`、扬声器 `duration_ms`），它等于留给治具的采集窗口，由 `board_config` 配置，是治具与被测板之间的时序契约。

---

## 七、客户如何集成

### 7.1 最简接入（3 处代码改动 + 1 份配置）

```c
/* ① 启动早期：初始化测试服务（一次） */
zc_test_service_init();

/* ②（可选）复用客户驱动则注册桥接；用 SDK 自带驱动则省略 */
zc_test_service_register_port(&my_port_ops);

/* ③ 主循环 / 某任务里：周期调用（唯一必需契约） */
while (1) {
    zc_test_service_poll(now_ms);
}
```

外加一份 `board_config.h`（填引脚/参数/阈值），menuconfig 勾选芯片 + 外设模块，`scons --buildlib` 产出 `.a`，链接进客户固件。

### 7.2 外设驱动二选一

- **客户桥接**：项目工程师在 `user/board/<项目>/port_bridge.c` 实现 `zc_port_ops_t` 字段，复用客户已有驱动；
- **SDK 自带驱动**：走 `test_svc/port_adapter/` 里的适配器，把 `soc_chip` 的 `zc_*_api.h` 实现转成 `zc_port_ops_t`，项目只需 `zc_test_service_register_port(zc_port_adapter_xxx_get())`。

### 7.3 给客户的交付包结构

```
zc_target_pcba_sdk_v1.0_stm32f4/
├── lib/
│   ├── libzc_target_gcc.a        # GCC 编译的静态库
│   ├── libzc_target_armcc.a      # Keil MDK 静态库
│   └── libzc_target_iar.a        # IAR 静态库
├── include/
│   └── zc_test_api.h             # 唯一需要包含的头文件
├── demo/
│   └── stm32f4_demo/             # 完整 Demo 工程
│       ├── main.c
│       ├── Makefile / .uvprojx
│       └── readme.md
└── 使用说明.md
```

**内部保留（不交付）**：SDK 完整源码（测试框架、协议栈、驱动）、治具主控固件、上位机测试脚本、PCBA 配置存档。

---

## 八、治具通讯协议

### 8.1 帧格式

基于测试项注册表设计为通用指令，不绑死具体外设：

```
| SOF(1B) | LEN(2B) | CMD(1B) | ITEM_ID(2B) | PARAMS(N B) | CRC16(2B) |
```

| 字段 | 说明 |
|---|---|
| SOF | 固定帧头（0xAA 0x55 双字节，用于帧同步） |
| LEN | 从 CMD 到 PARAMS 末尾的总长度 |
| CMD | 命令类型 |
| ITEM_ID | 测试项 ID（仅执行/查询命令有效） |
| PARAMS | 测试项参数（原始字节，测试项自行解析） |
| CRC16 | 帧完整性校验 |

响应帧同构，`CMD` 高位置 1 表应答，`PARAMS` 承载 `zc_test_result_t` 序列化结果。

### 8.2 应答码

| 码值 | 名称 | 说明 |
|:---:|:----:|------|
| 0x00 | ACK_PASS | 测试通过 |
| 0x01 | ACK_FAIL | 测试失败 |
| 0x02 | ACK_DATA | 通过 + 附加数据 |
| 0xFE | ACK_BUSY | 忙，请重试 |
| 0xFF | ACK_ERROR | 命令不支持或参数错误 |

### 8.3 命令集

| CMD | 命令 | 说明 |
|---|---|---|
| 0x01 | 进入测试模式 | 建议携带项目口令防误触发 |
| 0x02 | 退出测试模式 | — |
| 0x03 | 执行测试项 | 带 ITEM_ID + 参数，返回结果 |
| 0x04 | 查询异步测试项结果 | 异步测试项用 |
| 0x05 | 版本查询（扩展） | 返回 SDK 版本 + 测试项数量 |
| 0x06 | 枚举测试项（扩展） | 返回 ID + 名称列表 |

### 8.4 物理层与通信接口选择

物理层抽象为「发一包/收一包字节」，不绑定单一物理口：

| 接口 | 优先级 | 适用场景 |
|:----:|:------:|---------|
| UART | P0 | 默认接口，简单可靠，所有 MCU 都支持 |
| USB CDC | P1 | 高速数据传输，PC 直连 |
| 以太网 | P2 | 远程测试，多设备组网 |
| BLE | P3 | 无线测试，便携场景 |

每次只激活一个物理接口，menuconfig 互斥选择，避免多接口并发复杂度。治具侧通过顶针探针接触被测板的测试串口。

---

## 九、外设清单与测试模块映射（69 种外设）

《热销消费电子外设清单.xlsx》调研出 69 种外设，全部落入 `mod_comp` 的 11 个 class：

| class | 组件（外设） | 模板 | 典型接口 |
|---|---|---|---|
| audio | buzzer / mic / speaker | B / A / B | GPIO·PWM / PDM·I2S / I2S·Class-D |
| input | button / fingerprint / ir | A / A / B | GPIO·ADC / SPI / GPIO·PWM |
| media | camera / display / tp | C / C / A | DCMI / LCD / I2C·SPI |
| motor | bh / bl(FOC) / fan / water / haptic / stepper / servo / esc | B | PWM(+ADC) |
| network | ble / wifi / eth / gnss / nfc / zigbee / rf | C | UART·SPI·SDIO |
| sensor | 3d_tof / tof / pir / radar / light / imu / ppg / ecg / barometer / proximity / hall / lidar / aq / torque / temp | A | I2C·SPI·ADC·UART·GPIO |
| soc_peripheral | gpio/adc/dac/pwm/i2c/spi/uart/i2s/can/usb/sdio/dcmi/lcd/eth/hdmi/rs485 | C | 片上外设 |
| store | eeprom/emmc/nand/nor/sd_card/soc_flash | C | I2C·SPI·SDIO |
| power | battery / wireless_charge / meter / inverter / usbpd | A/B/C | I2C·ADC / PWM / UART |
| actuator | led / heater / triac | B | GPIO·PWM |

**含义**：任意一块 PCBA 的板上外设都能映射到上表若干组件；勾选对应组件 + 填 `board_config.h` 引脚，即完成该板测试程序定制。

---

## 十、操作系统兼容需求

### 10.1 OS 兼容性总表（历史调研）

早期需求调研了市场主流嵌入式 OS 及适配优先级：

| 类型 | OS | 典型场景 | 优先级 |
|------|----|---------|:------:|
| 裸机 | Bare Metal | 资源极度受限 MCU（<8KB RAM） | P0 |
| RTOS | FreeRTOS | 全球最广泛 | P0 |
| RTOS | RT-Thread | 国内最流行，有 nano 版 | P0 |
| RTOS | Zephyr | 增速最快，Nordic/Intel 主推 | P1 |
| RTOS | Azure RTOS(ThreadX) | 工业/医疗级认证 | P1 |
| RTOS | OpenHarmony/HarmonyOS | 国内 IoT/消费电子 | P1 |
| RTOS | μC/OS-II / III | 工业经典 | P2 |
| RTOS | Mbed OS | ARM 官方 | P2 |
| RTOS | NuttX | POSIX 兼容，飞控 | P2 |
| RTOS | LiteOS | 轻量 IoT | P2 |
| RTOS | AliOS Things / TencentOS Tiny / RIOT / embOS | IoT 生态 | P3 |
| RTOS | VxWorks | 航空/国防/工业 | P4 |

### 10.2 OS 适配矩阵（现行设计）

「零假设运行模型」决定 SDK 与 OS 的关系：**必需路径不依赖任何 OS**（早期规划的 sw_fwk 可选加速层已移除，设计保留，需要时按零假设原则重建）。

| 运行环境 | 必需路径 | 客户要做的事 |
|---|---|---|
| 裸机大循环 | `poll()` 在主循环周期调用 | 填 board_config + 3 行接入 |
| FreeRTOS / RT-Thread / Zephyr | `poll()` 在某任务里周期调用 | 同上 |
| uC/OS / LiteOS / 其它 RTOS | 同上 | 同上 |
| Linux（应用处理器） | `poll()` 在线程里调用 | 同上 + 桥接走 /dev 或客户驱动 |

**关键结论**：无论客户跑什么 OS，SDK 核心代码（`test_svc` + `mod_comp`）一行都不用改——软实时走非阻塞 `poll()`、硬实时走硬件中断、外设访问走 `zc_port_ops_t`/`zc_*_api.h`。

### 10.3 芯片兼容优先级（历史调研，概括）

早期规划按 P0~P8 优先级适配芯片：**首期 STM32（P0），后续逐步扩展** GD32、NXP、Nordic、全志、瑞芯微、Espressif ESP32（WiFi/BLE 产品）等，P8 为按客户需求定制的长尾厂商。实际落地以「具体项目需要」驱动，而非预先穷举。

### 10.4 OS 适配决策（关键决策记录）

| OS | 优先级 | 说明 |
|:---:|:------:|------|
| 裸机 | P0 | 资源受限场景，最小实现 |
| FreeRTOS | P0 | 全球最广泛 |
| RT-Thread | P0 | 国内最流行 |
| Zephyr | P1 | 增速最快 |
| Linux | P1 | Cortex-A 场景 |

---

## 十一、编译配置三条轴

一个客户项目产出的 `.a`，其编译配置是三条正交轴的组合：

| 轴 | 内容 | 现状 |
|---|---|---|
| 轴一：芯片型号选择 | `soc_chip/Kconfig` 架构→厂商→家族→型号层级 | 存量能力可用 |
| 轴二：工具链/ABI 匹配 | GCC 的 `-mcpu/-mfpu/-mfloat-abi` + 版本登记 | **真实缺口，需补 Kconfig 项** |
| 轴三：测试模块与驱动来源 | 模块开关 + 每外设三态来源（不测/客户桥接/SDK 驱动） | 布局已有，需扩展 |

- **轴二缺口**（已在代码核实）：GCC 分支没暴露 `-mcpu/-mfpu/-mfloat-abi` 配置，armclang 分支把 `-mfpu=fpv4-sp-d16 -mfloat-abi=hard` 硬编码。落地设计：在 `tools/Kconfig` 的 `TOOLCHAIN_GCC` 下新增 `Float ABI` 与 `FPU Variant` 两个 choice + `TOOLCHAIN_GCC_VERSION` 版本登记项，`zc_config.py` 删除硬编码、按配置拼装。
- **轴三落地**：在模块开关（如 `ZC_BL_MOTOR_COMP_EN`）下，为依赖的外设（pwm/adc/gpio）各加三态 choice；并用隐藏 bool 符号（如 `SOC_STM32F4XX_HAS_DRV_PWM`）做 menuconfig 自洽性拦截（选了 SDK 驱动但该芯片无驱动时报错，而非留到链接期）。

三条轴依赖方向单向（轴一 → 轴二/轴三的默认值与校验），无循环依赖；交付时三条轴各锁定一个组合写入 `.config` 存档。

---

## 12. 模块组件详细设计

### 12.1 电机模块（FOC 算法）

FOC 算法是纯软件、芯片解耦的典型：数学变换 + PI 调节器 + 硬件抽象接口（函数指针注入）。

```
zc_motor_foc_comp.c
├── FOC 算法核心（纯软件）
│   ├── zc_foc_run()         FOC 主循环
│   ├── zc_foc_set_speed()   设置目标转速
│   ├── zc_foc_get_current() 获取电流反馈
│   └── zc_foc_get_speed()   获取实测转速
├── 数学变换层（纯软件）
│   ├── clarke_transform()   Clark 变换 (Ia,Ib → Iα,Iβ)
│   ├── park_transform()     Park 变换 (Iα,Iβ → Id,Iq)
│   ├── inv_park_transform() 反 Park 变换
│   └── svpwm_calc()         SVPWM 计算
├── PI 调节器（纯软件）
└── 硬件抽象接口（函数指针注入）
    ├── adc_read(ch)   读电流采样
    ├── pwm_set(ch,duty) 设 PWM 占空比
    └── get_angle()    读霍尔/编码器角度
```

FOC 主循环八步：读三相电流 → Clark → 读转子角度 → Park → PI（Id_ref=0，Iq_ref=速度环输出）→ 反 Park → SVPWM → 输出 PWM。硬实时（20kHz）走 ADC 注入中断，与 OS 无关。

### 12.2 传感器模块（BH1750 光照）

```c
typedef struct {
    int32_t (*i2c_write)(uint8_t dev_addr, uint8_t reg, uint8_t *data, uint16_t len);
    int32_t (*i2c_read)(uint8_t dev_addr, uint8_t reg, uint8_t *data, uint16_t len);
    void    (*delay_ms)(uint32_t ms);
} zc_bh1750_hooks_t;
```

BH1750 地址 0x23（ADDR 接地）/0x5C（接 VCC），连续高分辨率模式，读值换算为 lux。硬件访问全部走 hooks 函数指针（复用客户 I2C 驱动），模块纯软件。

### 12.3 SOC 外设组件接口

| 组件 | 文件 | 核心接口 |
|------|------|---------|
| GPIO | `zc_gpio_comp.h` | `zc_gpio_set/get/toggle` |
| UART | `zc_uart_comp.h` | `zc_uart_send/recv` |
| I2C | `zc_i2c_comp.h` | `zc_i2c_write/read` |
| SPI | `zc_spi_comp.h` | `zc_spi_send_recv` |
| ADC | `zc_adc_comp.h` | `zc_adc_read/read_mv` |
| PWM | `zc_pwm_comp.h` | `zc_pwm_set/stop` |
| LCD | `zc_lcd_comp.h` | `zc_lcd_draw/fill` |
| USB | `zc_usb_comp.h` | `zc_usb_send/recv` |

---

## 13. SOC 外设驱动层设计

驱动文件清单（`soc_chip/soc_perip/`）：`zc_uart_dev.c`、`zc_gpio_dev.c`、`zc_i2c_dev.c`、`zc_spi_dev.c`、`zc_adc_dev.c`、`zc_pwm_dev.c`、`zc_lcd_dev.c`、`zc_usb_dev.c`、`zc_dac_dev.c`、`zc_sdio_dev.c`、`zc_can_dev.c`、`zc_dcmi_dev.c`、`zc_i2s_dev.c`。

实现策略：每个驱动文件通过条件编译宏（`BSP_USING_xxx`）控制是否编译，内部调用具体芯片的 HAL 库 API；引脚映射由 `zc_pin_def.h`/`zc_pinmap.h`（配置表生成）提供。上层 `mod_comp` 只认 `zc_*_api.h` 契约，不直接碰驱动实现。

---

## 14. 实际 PCBA 测试用例（4 个）

### 用例 A：厨房小家电 PCBA（空气炸锅）

| 项 | 内容 |
|---|---|
| 主控 / OS | STM32F103 / GD32（Cortex-M3/M4），裸机 |
| 外设→模块 | 加热丝→heater(B)、风扇电机→fan(B)、温度NTC→temp(A)、数码管→display(C)、按键→button(A)、蜂鸣器→buzzer(B) |
| 通讯 | UART |

### 用例 B：可穿戴 PCBA（智能手表）

| 项 | 内容 |
|---|---|
| 主控 / OS | Nordic nRF52832，FreeRTOS / Zephyr |
| 外设→模块 | OLED→display(C)、触摸→tp(A)、心率血氧→ppg(A)、IMU→imu(A)、电量计→battery(A)、振动→haptic(B)、BLE→ble(C)、按键→button(A) |
| 通讯 | UART（或复用 BLE） |

### 用例 C：扫地机器人 PCBA

| 项 | 内容 |
|---|---|
| 主控 / OS | ESP32-S3 或 STM32F4，FreeRTOS |
| 外设→模块 | 无刷电机→bl(B·FOC)、激光雷达→lidar(A)、ToF→tof(A)、摄像头→camera(C)、电池→battery(A)、WiFi→wifi(C)、扬声器→speaker(B)、按键→button(A)、LED→led(B) |
| 通讯 | UART / USB CDC |

### 用例 D：TWS 真无线耳机 PCBA

| 项 | 内容 |
|---|---|
| 主控 / OS | 恒玄 BES / 蓝牙 SoC（Cortex-M33），RT-Thread / 裸机 |
| 外设→模块 | 扬声器→speaker(B)、麦克风→mic(A)、电池→battery(A)、触控→tp(A)、BLE→ble(C)、LED→led(B) |
| 通讯 | UART（声学判定由治具采集） |

> 4 个用例覆盖裸机/FreeRTOS/RT-Thread/Zephyr、STM32/nRF52/ESP32/蓝牙SoC、小家电/穿戴/机器人/音频，证明「一套 SDK、按需勾选」可适配差异极大的 PCBA。

---

## 15. 工作流时序图

### 15.1 客户集成工作流

```mermaid
sequenceDiagram
    participant C as 客户工程师
    participant CFG as menuconfig/board_config
    participant BL as 构建(scons)
    participant FW as 客户固件
    C->>CFG: 选芯片平台 + 勾选外设模块
    C->>CFG: 填 board_config.h（引脚/参数/阈值）
    CFG->>BL: 生成配置表(zc_config.h + board_config.md 存档)
    C->>BL: scons --buildlib
    BL-->>C: 产出 zc_target_pcba.a 静态库
    C->>FW: main/任务里加 3 行(init + poll) + 链接 .a
    FW-->>C: 完成，烧录后配合治具测试
```

### 15.2 一次完整测试会话

```mermaid
sequenceDiagram
    participant H as 上位机 zc_host_sdk
    participant F as 治具 zc_fixture_sdk
    participant T as 被测PCBA(test_svc)
    participant M as mod_comp 组件
    H->>F: 开始测试批次(工位/SN)
    F->>T: 上电/复位 + 进入测试模式(0x01)
    F->>T: 版本查询(0x05)
    T-->>F: SDK版本 + 测试项数量
    F->>T: 枚举测试项(0x06)
    T-->>F: [ID1:电机, ID2:温度, ID3:蜂鸣器, ...]
    loop 每个测试项
        F->>T: 执行测试项 #N(0x03)
        T->>M: 分发到对应组件 self_test()
        M-->>T: code/step/测量值
        T-->>F: ACK + RESULT + VALUE
    end
    F-->>H: 汇总：良/不良 + 各测试项数据
    H->>H: 存档报告 + 历史对比
```

### 15.3 单个测试项执行（无刷电机 FOC 自检）

```mermaid
sequenceDiagram
    participant T as test_svc
    participant M as zc_bl_motor_comp
    participant H as 硬件(ADC/PWM/GPIO)
    T->>M: zc_bl_motor_self_test(cfg, report)
    M->>M: step=CHECK 预检
    M->>H: 读故障引脚
    M->>M: step=DRIVE 使能 + FOC 开环加速
    M->>H: PWM输出 + ADC采电流
    M->>M: step=JUDGE 电流判开路/短路/过流
    M->>H: 关断输出(安全态)
    M-->>T: report.code + step + 电流值
```

---

## 16. 跨芯片可移植性

- **已验证成立**：`zc_bl_motor_comp.c`、`zc_light_comp.c` 只 include `zc_*_api.h` 契约、不引用任何芯片专属头文件，因此只要目标芯片实现了对应的 `drv_*.c`（遵循 `zc_*_api.h` 签名），这两个模块可一行不改换芯片重编译——这是「补芯片型号」工作的价值出口。
- **已修复缺口**：ADC 位宽假设（原契约注释写死 12-bit），已通过 `zc_bl_motor_cfg_t.adc_max_count` 字段由 `board_config.h` 显式填写解决；契约层面（`zc_adc_cfg_t` 加 `resolution_bits`）尚未根治，留待接入非 12-bit 芯片时再决定。
- **未修复缺口**：GD32C10x/GD32VF10x 驱动未实现标准 `zc_adc_sample/sample_mv`（用了 `zc_adc_read_channel`），接到这两个芯片会编译不过——如实记录，作为前置阻塞项。
- **新芯片复用检查清单**：① 目标芯片是否有对应 `drv_*.c`；② 驱动签名是否与 `zc_*_api.h` 完全一致；③ ADC 位宽是否按实际填写 `adc_max_count`；④ 不满足则先补驱动，不能假设「芯片无关就是万能兼容」。

---

## 17. 分期实施计划

### 17.1 早期五期规划（需求书视角，按功能里程碑）

| 期 | 目标 | 关键任务 |
|---|---|---|
| 第一期 | 最小闭环（3~4 周） | 治具发 GPIO 测试命令 → STM32（裸机/FreeRTOS）执行 → 治具收到 Pass/Fail：定义帧格式/命令 ID、帧打包/CRC16、UART 适配、测试框架调度器、STM32 GPIO 驱动、GPIO 用例、系统控制用例、端到端 Demo |
| 第二期 | 标准外设用例库（4~6 周） | UART/SPI/I2C/ADC/PWM/Timer/Flash/SDIO 八类外设测试 |
| 第三期 | 多接口 + 第二款芯片 | USB CDC、以太网、BLE 接口；GD32 支持 |
| 第四期 | OS 适配扩展 | Zephyr、Azure RTOS、OpenHarmony、Linux、Android、μC/OS 等按需 |
| 第五期 | 工具链完善 | 治具 Python 脚本、上位机、报告格式、打包脚本、AI 自动配置（远期） |

### 17.2 现行架构路线图（实施方案视角，按架构验证推进）

| 阶段 | 内容 |
|---|---|
| 阶段 0 | 暂停批量补芯片型号，转向架构验证 |
| 阶段 1（MVP） | 最小垂直切片：`test_svc` 的 init/poll/register_port 骨架 + 只实现 GPIO 一组 port_ops + 只做一个 GPIO 回环测试项 + STM32F429 走 soc_chip 适配器 + 模拟函数调 `zc_test_item_invoke()` 验证注册表分发，全程真实编译链接 |
| 阶段 2 | 补完通信：真实治具协议解析（帧编解码、CRC、进入/退出测试模式信令） |
| 阶段 3 | 补完测试项与 zc_port_ops_t 全字段（i2c/spi/pwm/adc/uart） |
| 阶段 4 | 按实际项目需要扩展：芯片型号按需补、既有 FOC/BH1750 模块改造纳入 |

原则：阶段 1 不追求功能完整，追求「证明架构成立、编译链接无阻塞」。

---

## 18. 交付检查清单与验证策略

**交付前强制核查**：
- 中断向量冲突核查（走 soc_chip 路径的外设，ISR 名与客户源码符号级核对）；
- 工具链/ABI 一致性核查（版本、`-mcpu/-mfpu/-mfloat-abi` 与客户工程一致，书面记录）；
- `zc_port_ops_t` 覆盖范围核查（每个测试项依赖的字段均已注册，未覆盖明确标「跳过」）；
- 测试模式仲裁回调核查（`on_enter/exit_test_mode` 非空实现）；
- 测试串口误触发防护核查（口令机制已配置）。

**验证策略**：
- `arm-none-eabi-gcc -fsyntax-only -Wall -Wextra` 逐个 `.c` 语法检查；
- `scons` 全量编译链接（捕获重复符号/未定义符号）；
- `test_svc` 状态机与协议编解码用 host gcc 写单元测试（不依赖硬件）；
- 真实硬件行为（GPIO 电平、通信时序）需真实板卡验证。

---

## 19. 风险与应对

| 风险 | 影响 | 应对措施 |
|------|------|---------|
| 命令 ID 后期频繁变更 | 治具与 SDK 两端同步成本高 | 第一期冻结核心 ID，扩展用预留段 |
| 多芯片 HAL 差异大 | 驱动移植工作量大 | 定义统一 mod_comp 接口，各芯片在驱动层适配 |
| 客户 MCU 资源有限 | 库体积需控制 | menuconfig 按需裁剪，不编入未使用测试用例 |
| UART 丢帧 | 测试结果误判 | DMA 接收 + 帧头同步 + CRC 双重保障 |
| 多接口并发 | 协议层复杂度上升 | 每次只激活一个物理接口，menuconfig 互斥选择 |
| OS 种类繁多，适配量难估计 | 排期风险 | 按优先级分期（P0→P4），回调钩子机制隔离 OS 依赖 |
| POSIX 接口在裸机/轻量 RTOS 不完整 | 编译失败 | 回调钩子机制隔离 OS 依赖（现行设计已废弃 POSIX，见 22 节） |
| Linux/Android 用户态与内核态差异 | 驱动访问路径不同 | Linux 路径通过 `/dev/xxx` + ioctl，单独适配层 |
| 三库（目标板/治具/上位机）联调复杂 | 问题定位困难 | 每层提供 mock 桩和日志开关，支持离线模拟联调 |

---

## 20. 关键决策记录

| 决策 | 结论 | 理由 |
|------|------|------|
| GPIO 配置方式 | menuconfig + Python 生成 | 兼顾统一入口和灵活性 |
| 通信接口 | UART 为默认（P0），USB/ETH/BLE 按需 | 简单可靠、全 MCU 支持 |
| OS 适配 | 零假设 poll（核心 OS 无关） | 覆盖裸机到 Linux，一行不改 |
| 驱动复用 | zc_port_ops_t 桥接（客户驱动）或 soc_chip 适配器（SDK 驱动） | 二选一，复用而非重写 |
| 接口风格 | 扁平函数 `zc_xxx_func`，不引入 fd 模型 | 零 ROM 开销、可读性好 |
| 交付形式 | 静态库 .a 为主，.so 可选 | 保护知识产权，嵌入客户固件 |

---

## 21. 当前实现状态

| 模块 | 状态 | 说明 |
|---|---|---|
| 编译系统 | ✅ 完善 | Kconfig + SCons + zc_config.py |
| soc_perip 契约 | ✅ 就绪 | 13 个 `zc_*_api.h` + `zc_pin_def.h` |
| soc_chip 驱动 | ◐ 部分 | STM32F4/F1 有驱动，其余占位 |
| mod_comp | ◐ 框架齐全 | 69 组件搭好；`bl_motor`(FOC)/`light`(BH1750)/`buzzer/mic/speaker` 精修，其余 A/B/C 模板生成 |
| sw_fwk | ❌ 已移除 | OS 抽象可选加速层，零调用，设计保留于本文档 |
| test_svc | ⚪ 规划中 | poll、zc_port_ops_t、测试项注册表、协议尚未落地 |

**演进主线**：先落地 `test_svc`（必需路径），把 `mod_comp` 的 `self_test` 注册成测试项接入治具协议；再按客户板子做 `board_config` 接线。

---

## 22. 历史设计覆盖与开放问题

早期草案（需求书/方案设计书）中有两处设计与现行架构冲突，已明确覆盖：

1. **废弃 `zc_sdk_start()` 阻塞模型**：早期设计的客户集成是 `zc_hal_init(); zc_sdk_init(); zc_sdk_start();`（阻塞、独占线程、不返回）。这与「零假设」原则冲突，已统一改为非阻塞 `zc_test_service_poll(now_ms)` 轮询模型；`zc_hal_init()` 的「SDK 负责初始化 MCU 底层」定位也修正为「底层初始化是客户职责」。

2. **废弃 POSIX 依赖**：早期需求书提出「遵循 POSIX 标准（pthread_t/sem_t 等）」，但裸机环境无 POSIX 层会导致编译不过。已明确：`test_svc/core` 核心代码只用 C99 标准库，不得出现 POSIX 类型/调用；POSIX/RTOS API 只能作可选加速路径。

**开放问题**：
- 治具协议鉴权口令的具体生成/校验策略；
- 桥接实现清单/向导（帮新项目快速完成 `zc_port_ops_t` 桥接）；
- `on_enter/exit_test_mode` 的典型架构参考实现（裸机/RTOS）；
- 上位机↔治具协议（独立设计）；
- 治具硬件测试点预留（与硬件团队同步）；
- `zc_adc_cfg_t` 是否加 `resolution_bits` 的契约层面根治。

---

## 附：交付物清单

### 给客户的交付包

```
zc_target_pcba_sdk_v1.0_stm32f4/
├── lib/           # GCC/Keil/IAR 三套静态库
├── include/       # zc_test_api.h（唯一头文件）
├── demo/          # 完整 Demo 工程
└── 使用说明.md
```

### 内部保留（不交付）

SDK 完整源码、治具主控固件、上位机测试脚本、PCBA 配置存档（pcba_archive/）。

---

## 相关文档

- 《doc/热销消费电子外设清单.xlsx》——外设调研清单（69 种）
- 《doc/mod_comp模块设计规划.md》——测试逻辑层设计
- 《doc/第一阶段：SOC芯片外设驱动设计阶段.md》——芯片驱动分层
- 《doc/编译手册.md》《readme.md》——编译系统
- 各 `mod_comp/*/测试计划.md`——每个组件负责测什么








