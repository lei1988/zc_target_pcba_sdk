# mod_comp 模块组件目录 —— 系统性设计规划

> **文档版本**：v1.0
> **日期**：2026-08-16
> **状态**：设计规划（待评审）
> **配套文档**：《热销消费电子外设清单.xlsx》《pcba_sdk产品定义说明.md》《PCBA测试SDK实施方案.md》

---

## 1. 目的与范围

`mod_comp/` 是本 SDK 的"外设测试逻辑层"，每类外设一个组件（component），负责把"治具发来的一条测试指令"翻译成"对某一类板上外设的自检动作"，并把结果回传。本文档规划：

1. 目录/分类体系（11 个 class）；
2. 统一组件接口规范（三类模板 + 命名/结果码约定）；
3. 组件与底层契约（`zc_port_ops_t` / `zc_*_api.h`）的衔接方式；
4. 配置与编译组织（Kconfig / SConscript / board_config）；
5. 全部 69 种外设测试程序的归属清单与实施顺序。

本文档只做"如何设计"，不展开单个外设的具体驱动算法（那是每个 `zc_*_comp.c` 的实现细节）。

---

## 2. 现状盘点

### 2.1 契约层（已经就绪）

`soc_chip/soc_perip/include/` 下已有 13 个与芯片无关的语义接口，由 `soc_chip/<arch>/<vendor>/.../drv/drv_*.c` 实现：

| 契约头文件 | 关键接口 |
|---|---|
| `zc_gpio_api.h` | `zc_gpio_init / write / read / toggle` |
| `zc_i2c_api.h` | `zc_i2c_init / write_reg / read_reg / write / read / probe` |
| `zc_spi_api.h` | `zc_spi_init / transfer / send / recv` |
| `zc_pwm_api.h` | `zc_pwm_init / start / stop / set_freq / set_duty` |
| `zc_adc_api.h` | `zc_adc_init / sample / sample_mv` |
| `zc_uart_api.h` | `zc_uart_init / send / recv / recv_byte` |
| `zc_i2s_api.h` / `zc_can_api.h` / `zc_dac_api.h` / `zc_lcd_api.h` / `zc_sdio_api.h` / `zc_timer_api.h` / `zc_usb_api.h` | 对应外设初始化 + 操作 |
| `zc_pin_def.h` | `ZC_PIN(port, pin)` 引脚编码 + 全端口别名 |

### 2.2 组件层（39 个文件，2 个已实现）

`mod_comp/` 现有 9 个 class 目录，共 39 个组件文件。其中：

- **已实现（范式）**：`motor/zc_bl_motor_comp`（FOC 电机自检）、`sensor/zc_light_comp`（BH1750 光照）。
- **空存根**：其余 37 个 `.c` 只有文件头注释，接口尚未定义。
- **管理模块**：`mod_comp_mgt.c/.h` 目前为空，尚未承担"组件注册/汇总"职责。

### 2.3 已有范式（设计基准）

`zc_bl_motor_comp` 与 `zc_light_comp` 已经隐含了一致的组件形态，本规划把它固化为强制规范：

- **纯软件逻辑**：只 `#include "zc_*_api.h"`，不 include 任何芯片头文件；
- **配置外置**：`zc_<name>_cfg_t` 的字段全部来自 `board_config.h` 宏，组件内不含硬编码引脚/阈值；
- **安全关断**：执行器自检无论成败，最终一定 `disable()` 关断输出；
- **可判定结果**：统一 `zc_<name>_selftest_code_t` 结果码 + `zc_<name>_selftest_report_t` 报告（含测量值）；
- **不抢调度权**：只提供"被调用"接口（`init / enable / step / read / self_test`），不自行创建任务或定时器。

---

## 3. 设计目标与原则

| 原则 | 说明 | 验证锚点 |
|---|---|---|
| 单一职责 | 一个组件只测一类外设，不掺杂板级接线逻辑 | `board_app.c` 专职"接线" |
| 芯片/平台解耦 | 组件只认契约，不认芯片 | `#include "zc_i2c_api.h"` 而非 `stm32f4xx.h` |
| 配置驱动 | 引脚/参数/阈值全部由 `board_config.h` 注入 | `zc_bl_motor_cfg_t` 无默认阈值 |
| 非阻塞可组合 | 组件可被 poll 周期驱动，也可被单次 `self_test` 调用 | `zc_bl_motor_step()` |
| 安全关断 | 执行器类自检结束必须回到安全态 | `zc_bl_motor_self_test()` 末尾 `disable()` |
| 结果可解析 | 结果码 + 测量值结构化，供治具/上位机消费 | `zc_bl_motor_selftest_report_t` |

---

## 4. 目录与分类体系（11 个 class，69 个组件）

在现有 9 个 class 基础上**新增 `power/`、`actuator/` 两个目录**，并把建议新增的 30 个组件归位。分类按"功能角色"正交划分，与 `Kconfig` 的 `ZC_<CLASS>_CLASS_EN` 一一对应。

```
mod_comp/
├── audio/        # 音频：发声/拾音
├── input/        # 人的输入：按键/指纹/红外遥控
├── media/        # 媒体：显示/摄像/触摸
├── motor/        # 运动执行：各类电机（含振动/步进/舵机/电调）
├── network/      # 无线/有线通信：BLE/WiFi/ETH/定位/NFC/Zigbee/RF
├── sensor/       # 传感器：物理量/环境/生物
├── soc_peripheral/ # 芯片片上外设接口的测试程序（接口层）
├── store/        # 存储：EEPROM/eMMC/NAND/NOR/SD/片内
├── power/        # 电源能量（新增）：电池/无线充/逆变/计量/PD
├── actuator/     # 非运动输出执行器（新增）：加热/调光/LED
└── misc/         # 杂项（预留）
```

### 4.1 各目录组件归属

| class | 已有组件 | 建议新增组件 | 小计 |
|---|---|---|---|
| audio | buzzer, mic, speaker | — | 3 |
| input | button | fingerprint, ir | 3 |
| media | camera, display, tp | — | 3 |
| motor | bh_motor, bl_motor, fan_motor, water_motor | haptic, stepper, servo, esc | 8 |
| network | ble, wifi, eth | gnss, nfc, rf, zigbee | 7 |
| sensor | 3d_tof, tof, pir, radar, light | imu, ppg, ecg, barometer, proximity, hall, lidar, temp, aq, torque | 15 |
| soc_peripheral | adc, can, dac, dcmi, eth, gpio, i2c, i2s, lcd, pwm, sdio, spi, uart, usb | hdmi, rs485 | 16 |
| store | eeprom, emmc, nand_flash, nor_flash, sd_card, soc_flash | — | 6 |
| power | — | battery, wireless_charge, meter, inverter, usbpd | 5 |
| actuator | — | led, heater, triac | 3 |
| misc | — | — | 0 |
| **合计** | **39** | **30** | **69** |

> 说明：`soc_peripheral/` 下的组件是"片上外设接口"这一层的自检（如 GPIO 回环、I2C 扫描、UART 自发自收），它既是接口驱动，也作为测试项存在，与 `power/actuator` 等"板级器件"组件分层清晰：接口层验证"总线本身通不通"，器件层验证"挂在总线上的那个器件好没好"。

---

## 5. 统一组件接口规范

把 `zc_bl_motor_comp`（执行器）与 `zc_light_comp`（传感器）的形态固化为三类模板，69 个组件全部套用，保证"看一眼就知道怎么用"。

### 5.1 三类组件形态

**A 类：传感器 / 输入类**（sensor、input 的大部分，以及 power 里的计量类）
- 特点：被动读数，无输出，无需安全关断。

```c
int  zc_<name>_init(const zc_<name>_cfg_t *cfg);              // 探测总线 + 器件上电
int  zc_<name>_read_<量>(<type> *out);                        // 读一次测量值（lux/℃/mg...）
int  zc_<name>_self_test(const zc_<name>_selftest_cfg_t *cfg,
                         zc_<name>_selftest_report_t *rep);   // 可选：读数 + 阈值判定
```

**B 类：执行器 / 电机类**（motor、actuator、audio 输出、power 里的逆变/无线充发射）
- 特点：有输出、有安全风险，必须提供 enable/disable 与安全关断。

```c
int  zc_<name>_init(const zc_<name>_cfg_t *cfg);
int  zc_<name>_enable(void);                                  // 使能输出
int  zc_<name>_disable(void);                                 // 关断输出（安全态）
int  zc_<name>_step(void);                                    // 周期驱动一帧（软实时），可选
int  zc_<name>_get_result(zc_<name>_result_t *res);           // 取运行态测量值
int  zc_<name>_self_test(const zc_<name>_selftest_cfg_t *cfg,
                         zc_<name>_selftest_report_t *rep);   // 阻塞式完整自检（末尾必 disable）
```

**C 类：接口 / 通信 / 存储类**（soc_peripheral、network、store，以及 power 里的 PD 协议）
- 特点：验证"通道"是否通，操作按接口语义（send/recv、transfer、read/write、probe）。

```c
int  zc_<name>_init(const zc_<name>_cfg_t *cfg);
int  zc_<name>_<操作>(...);                                   // 按接口语义：send/recv/transfer/read/write
int  zc_<name>_self_test(const zc_<name>_selftest_cfg_t *cfg,
                         zc_<name>_selftest_report_t *rep);   // 回环/扫描/读ID/读写校验
```

### 5.2 命名规范（强制）

| 元素 | 规则 | 示例 |
|---|---|---|
| 文件名 | `zc_<device>_comp.c/.h`，device 用下划线小写 | `zc_bl_motor_comp.c`、`zc_sd_card_comp.c` |
| 头文件保护 | `__ZC_<DEVICE>_COMP_H` | `__ZC_BL_MOTOR_COMP_H` |
| 配置结构 | `zc_<device>_cfg_t` | `zc_light_cfg_t` |
| 结果/报告 | `zc_<device>_result_t` / `zc_<device>_selftest_report_t` | `zc_bl_motor_result_t` |
| 结果码 | `zc_<device>_selftest_code_t`，`PASS = 0` 起步 | `ZC_BL_MOTOR_SELFTEST_PASS` |
| 函数 | `zc_<device>_<动作>` | `zc_light_read_lux()` |
| 编译开关 | `ZC_<DEVICE>_COMP_EN`（Kconfig 生成） | `ZC_LIGHT_COMP_EN` |

### 5.3 自检结果码统一约定

每个组件定义自己的 `zc_<device>_selftest_code_t`，但**前若干项保持同一语义**，便于上位机/治具统一归类：

| 通用取值 | 语义 | 说明 |
|---|---|---|
| `0` `..._PASS` | 通过 | 测量值落在合理区间 |
| `1` `..._FAIL_NOT_INIT` | 未初始化 | `self_test` 前没调 `init` |
| `2` `..._FAIL_COMM` | 通信失败 | 总线探测无响应 / 器件无应答 |
| `3` `..._FAIL_OUT_OF_RANGE` | 测量值超限 | 开路/短路/参数错误 |
| `4+` | 组件特有失败 | 如 `FAIL_FAULT_PIN`、`FAIL_TRIPPED`、`FAIL_NO_CURRENT` |

`self_test` 的返回值只表达"是否成功执行了判定流程"（0/-1），"通过与否"一律看 `report->code`——与 `zc_bl_motor_self_test` 现有约定一致，避免把"执行失败"和"判定不通过"混为一谈。

### 5.4 与 test_svc 结果码的映射

组件层 `zc_<device>_selftest_code_t` 到 `test_svc/zc_test_item.h` 的 `zc_test_result_t` 只做一次归一化，收敛在 `mod_comp_mgt` 里：

| 组件结果 | `zc_test_result_code_t` |
|---|---|
## 6. 与底层契约、test_svc 的衔接

### 6.1 现状与定案之间的落差

- 现状：`zc_bl_motor_comp.c` / `zc_light_comp.c` 直接 `#include "zc_pwm_api.h"`、`zc_i2c_api.h` 并调用——组件编译期**静态绑定**到 `soc_chip` 的标准驱动。
- 定案（产品定义第 5、7 节）：`mod_comp` 测试逻辑应**只认 `zc_port_ops_t`** 一层函数指针契约，`soc_chip` 标准驱动只是"填契约的一种实现手段"。

二者不冲突，只是接入粒度不同。规划统一为"组件写一遍逻辑、两条接入路径"：

### 6.2 组件内部统一通过薄适配层访问硬件

新增 `mod_comp/zc_comp_hal.h`（薄适配层，仅做函数/宏转发），组件只 `#include` 它，不直接 `#include zc_*_api.h`：

```
mod_comp/组件逻辑  ──▶  zc_comp_hal.h  ──┬─(DIRECT 模式)──▶ zc_*_api.h ──▶ soc_chip 标准驱动
                                          └─(PORT_OPS 模式)─▶ zc_port_ops_t ──▶ 客户驱动 / port_adapter
```

- `DIRECT` 模式（默认，当前实现路径）：`zc_comp_hal.h` 把调用直接映射到 `zc_*_api.h`，适合"我方提供完整驱动"的常规项目，落地最快。
- `PORT_OPS` 模式（满足零假设/客户驱动复用）：`zc_comp_hal.h` 把调用映射到 `zc_port_ops_t` 的函数指针，由 `test_svc` 注册进来的 `zc_port_ops_t` 提供实现，客户可复用自己程序里已跑通的驱动。

用编译宏 `ZC_COMP_HAL_PORT_OPS` 切换，组件源码零改动。两条路径共享同一套 `zc_<name>_cfg_t` 与 `zc_<name>_selftest_report_t`。

### 6.3 `mod_comp_mgt` 的职责（当前为空，需实现）

`mod_comp_mgt.c/.h` 作为组件层对外的统一出口，承担三件事：

1. **组件注册表**：把"已启用的组件"（`ZC_<DEVICE>_COMP_EN`）收集成一张表，每项含 `item_id / name / self_test 函数指针 / 所属 class`。
2. **测试项注册**：初始化阶段把每个组件的 `self_test` 包装成 `zc_test_item_fn_t`，批量注册到 `test_svc`（`zc_test_item_register`），治具即可用统一的"执行测试项 #N"指令触发任意组件自检。
3. **结果归一化**：把组件层 `zc_<device>_selftest_code_t` 映射到 `zc_test_result_t`（见 5.4），并统一填充 `value` 测量值、`elapsed_ms`。

---

## 7. 配置与编译组织

### 7.1 Kconfig（两级）

- 第一级（`mod_comp/Kconfig`）：`menuconfig ZC_<CLASS>_CLASS_EN` 开关，按 class 分菜单（现有 9 个 + 新增 `ZC_POWER_CLASS_EN`、`ZC_ACTUATOR_CLASS_EN`）。
- 第二级（每个 class 的 `Kconfig`）：`config ZC_<DEVICE>_COMP_EN` 组件开关，`bool` + help 说明。

```kconfig
# mod_comp/power/Kconfig（新增目录示例）
menuconfig ZC_POWER_CLASS_EN
    bool "Enable Power class"
    default n

if ZC_POWER_CLASS_EN
config ZC_BATTERY_COMP_EN
    bool "Enable Battery (fuel gauge / charger) component"
    default n
config ZC_WIRELESS_CHARGE_COMP_EN
    bool "Enable Wireless charge component"
    default n
config ZC_METER_COMP_EN
    bool "Enable Energy metering component"
    default n
config ZC_INVERTER_COMP_EN
    bool "Enable Inverter (AC output) component"
    default n
config ZC_USBPD_COMP_EN
    bool "Enable USB-PD component"
    default n
endif
```

### 7.2 SConscript（与现有约定一致）

`mod_comp/SConscript` 用 `if GetDepend(['ZC_<CLASS>_CLASS_EN'])` 决定是否进 class 子目录；class 内 `SConscript` 遍历本目录 `.c` 并按组件宏剪裁：

```python
# mod_comp/power/SConscript（示例）
import os
from building import *

cwd  = GetCurrentDir()
src  = Glob('*.c')
CPPPATH = [cwd]

group = DefineGroup('power', src, depend = ['ZC_POWER_CLASS_EN'], CPPPATH = CPPPATH)
Return('group')
```

> 现状 class 内 SConscript 是"按组件宏分别 define group"，也可统一为 `Glob('*.c')` 再由 `.c` 文件头用 `#ifdef ZC_<DEVICE>_COMP_EN` 包住（推荐，减少 SConscript 维护）。二选一，需全仓库统一。

### 7.3 board_config 接线（配置驱动适配）

每类组件在 `user/board/<项目>/board_config.h` 里对应一段宏（引脚/参数/阈值），由 `board_app.c` 填入 `zc_<name>_cfg_t` 后 `zc_<name>_init()`；修改后用 `tools/gen_board_config_table.py` 重新生成 `board_config.md` 存档。这是"每款 PCBA 一份可追溯配置表"的落地，组件内部不感知任何板级细节。

---

## 8. 组件清单总表（69 个）

图例：**✅**=已实现（范式）　**📄**=已有空存根（待实现接口）　**🆕**=建议新增。类别：A=传感器/输入，B=执行器/电机，C=接口/通信/存储。

### audio（3）
| 模块 | 中文 | 类别 | 接口依赖 | 状态/优先级 |
|---|---|---|---|---|
| zc_buzzer_comp | 蜂鸣器 | B | GPIO/PWM | 📄 |
| zc_mic_comp | 麦克风 | A | PDM/I2S/ADC | 📄 |
| zc_speaker_comp | 扬声器 | B | I2S/PWM/Class-D | 📄 |

### input（3）
| 模块 | 中文 | 类别 | 接口依赖 | 状态/优先级 |
|---|---|---|---|---|
| zc_button_comp | 按键 | A | GPIO/ADC | 📄 |
| zc_fingerprint_comp | 指纹 | A | SPI/UART | 🆕 P1 |
| zc_ir_comp | 红外遥控收发 | C | GPIO/PWM | 🆕 P1 |

### media（3）
| 模块 | 中文 | 类别 | 接口依赖 | 状态/优先级 |
|---|---|---|---|---|
| zc_camera_comp | 摄像头 | C | DCMI/MIPI CSI | 📄 |
| zc_display_comp | 显示屏 | C | LCD/LVDS/DSI/SPI | 📄 |
| zc_tp_comp | 触摸屏 | A | I2C/SPI | 📄 |

### motor（8）
| 模块 | 中文 | 类别 | 接口依赖 | 状态/优先级 |
|---|---|---|---|---|
| zc_bh_motor_comp | 有刷电机 | B | PWM/H桥 | 📄 |
| zc_bl_motor_comp | 无刷电机(FOC) | B | PWM+ADC+GPIO | ✅ |
| zc_fan_motor_comp | 风扇电机 | B | PWM/ADC | 📄 |
| zc_water_motor_comp | 水泵电机 | B | PWM | 📄 |
| zc_haptic_comp | 振动/线性马达 | B | PWM/专用驱动 | 🆕 P0 |
| zc_stepper_comp | 步进电机 | B | PWM/GPIO | 🆕 P0 |
| zc_servo_comp | 舵机 | B | PWM | 🆕 P1 |
| zc_esc_comp | 电子调速器 | B | PWM/ADC | 🆕 P2 |

### network（7）
| 模块 | 中文 | 类别 | 接口依赖 | 状态/优先级 |
|---|---|---|---|---|
| zc_ble_comp | BLE | C | UART/SPI/SDIO | 📄 |
| zc_wifi_comp | WiFi | C | SDIO/UART/USB | 📄 |
| zc_eth_comp | 以太网 | C | RMII/MII | 📄 |
| zc_gnss_comp | 定位(GPS/北斗) | C | UART/I2C | 🆕 P1 |
| zc_nfc_comp | NFC | C | I2C/SPI/NCI | 🆕 P1 |
| zc_zigbee_comp | Zigbee/Thread | C | UART/SPI | 🆕 P2 |
| zc_rf_comp | 图传/遥控射频 | C | 2.4G/Sub-1G | 🆕 P2 |

### sensor（15）
| 模块 | 中文 | 类别 | 接口依赖 | 状态/优先级 |
|---|---|---|---|---|
| zc_light_comp | 环境光 | A | I2C | ✅ |
| zc_pir_comp | PIR 人体红外 | A | GPIO/ADC | 📄 |
| zc_tof_comp | ToF 测距 | A | I2C | 📄 |
| zc_3d_tof_comp | 3D ToF | A | I2C/MIPI | 📄 |
| zc_radar_comp | 毫米波雷达 | A | SPI/GPIO | 📄 |
| zc_imu_comp | IMU(加/陀/磁) | A | I2C/SPI | 🆕 P0 |
| zc_ppg_comp | 心率/血氧 PPG | A | I2C | 🆕 P0 |
| zc_temp_comp | 温湿度 | A | I2C/ADC/NTC | 🆕 P0 |
| zc_barometer_comp | 气压计 | A | I2C | 🆕 P1 |
| zc_proximity_comp | 接近 | A | I2C/GPIO | 🆕 P1 |
| zc_hall_comp | 霍尔 | A | GPIO/ADC/I2C | 🆕 P1 |
| zc_lidar_comp | 旋转激光雷达 | A | UART/SPI | 🆕 P1 |
| zc_ecg_comp | 心电 ECG | A | I2C/AFE | 🆕 P1 |
| zc_aq_comp | 空气质量(PM2.5/VOC) | A | UART/I2C/ADC | 🆕 P1 |
| zc_torque_comp | 力矩/踏频 | A | ADC/I2C | 🆕 P2 |

### soc_peripheral（16）
| 模块 | 中文 | 类别 | 接口依赖 | 状态/优先级 |
|---|---|---|---|---|
| zc_gpio_comp | GPIO | C | 数字IO | 📄 |
| zc_adc_comp | ADC | C | 模拟采集 | 📄 |
| zc_dac_comp | DAC | C | 模拟输出 | 📄 |
| zc_pwm_comp | PWM | C | 脉宽调制 | 📄 |
| zc_i2c_comp | I2C | C | 两线总线 | 📄 |
| zc_spi_comp | SPI | C | 四线总线 | 📄 |
| zc_uart_comp | UART | C | 串口 | 📄 |
| zc_i2s_comp | I2S | C | 音频总线 | 📄 |
| zc_can_comp | CAN | C | CAN总线 | 📄 |
| zc_usb_comp | USB | C | USB | 📄 |
| zc_sdio_comp | SDIO | C | SD总线 | 📄 |
| zc_dcmi_comp | DCMI | C | 摄像头并行 | 📄 |
| zc_lcd_comp | LCD | C | 显示控制器 | 📄 |
| zc_eth_comp | 以太网 MAC | C | MII/RMII | 📄 |
| zc_hdmi_comp | HDMI/DP | C | HDMI/DP | 🆕 P1 |
| zc_rs485_comp | RS485 | C | UART差分 | 🆕 P2 |

### store（6）
| 模块 | 中文 | 类别 | 接口依赖 | 状态/优先级 |
|---|---|---|---|---|
| zc_eeprom_comp | EEPROM | C | I2C/SPI | 📄 |
| zc_emmc_comp | eMMC | C | SDIO | 📄 |
| zc_nand_flash_comp | NAND Flash | C | ONFI | 📄 |
| zc_nor_flash_comp | NOR Flash | C | SPI/QSPI | 📄 |
| zc_sd_card_comp | SD 卡 | C | SDIO/SPI | 📄 |
| zc_soc_flash_comp | 片内 Flash | C | 内部总线 | 📄 |

### power（5，新增目录）
| 模块 | 中文 | 类别 | 接口依赖 | 状态/优先级 |
|---|---|---|---|---|
| zc_battery_comp | 电池电量计/充放电 | B/A | I2C/ADC | 🆕 P0 |
| zc_wireless_charge_comp | 无线充电 | B | I2C/PWM | 🆕 P1 |
| zc_meter_comp | 电能计量 | A | UART/I2C | 🆕 P1 |
| zc_inverter_comp | 逆变器(AC) | B | PWM/IGBT | 🆕 P2 |
| zc_usbpd_comp | USB-PD | C | USB/CC | 🆕 P2 |

### actuator（3，新增目录）
| 模块 | 中文 | 类别 | 接口依赖 | 状态/优先级 |
|---|---|---|---|---|
| zc_led_comp | LED 灯效/RGB | B | GPIO/PWM | 🆕 P0 |
| zc_heater_comp | 加热片/PTC | B | PWM/ADC | 🆕 P1 |
| zc_triac_comp | 可控硅调光 | B | PWM/过零 | 🆕 P2 |

**统计**：已有 39（✅ 2 个实现 + 📄 37 个空存根），建议新增 30（P0=7 / P1=15 / P2=8），合计 69。

---

## 9. 实施顺序与里程碑

| 里程碑 | 内容 | 交付物 |
|---|---|---|
| M0 规范固化 | 落地 `zc_comp_hal.h`、`mod_comp_mgt`（注册表/结果归一化）、新增 `power/actuator` 两个目录的 Kconfig/SConscript 骨架 | 模板 + 管理模块 |
| M1 补齐接口层 | 实现 14 个 `soc_peripheral` 组件（GPIO 回环、I2C 扫描、UART 自发自收、SPI 回环/读ID、ADC/PWM/DAC 等），作为其余组件的地基 | 接口层自检 |
| M2 补齐已有组件 | 实现剩余 23 个已有空存根（audio/input/media/motor/network/sensor/store） | 39 个组件全部可用 |
| M3 新增 P0 | imu / battery / temp / led / stepper / haptic / ppg（7 个高频刚需） | 覆盖主流小家电/穿戴 |
| M4 新增 P1 | gnss/nfc/fingerprint/barometer/proximity/hall/lidar/ecg/ir/heater/servo/wireless_charge/hdmi/aq/meter（15 个） | 覆盖中频品类 |
| M5 新增 P2 | esc/rs485/usbpd/rf/torque/triac/zigbee/inverter（8 个低频可选） | 覆盖长尾品类 |

> 顺序原则：先接口层后器件层（器件依赖接口）、先已有后新增、先 P0 后 P2；每个里程碑都保持"可编译 + 可跑单测"。

---

## 10. 单个组件交付检查清单

每个 `zc_<name>_comp` 交付时必须齐备以下 6 项，缺一不可：

1. `zc_<name>_comp.h`：`cfg_t` / `result_t` / `selftest_code_t` / `selftest_report_t` + 三类模板接口；
2. `zc_<name>_comp.c`：纯软件逻辑，只 include `zc_comp_hal.h`，无芯片头文件、无硬编码阈值；
3. Kconfig 项：`ZC_<DEVICE>_COMP_EN`；
4. SConscript 收录（或 `Glob('*.c')` + `.c` 内 `#ifdef` 包住）；
5. `board_config.h` 对应宏段 + `board_app.c` 接线；
6. 自检报告结构与结果码符合 5.3/5.4 约定（`PASS=0`，`self_test` 返回 0/-1 只表流程成败）。




