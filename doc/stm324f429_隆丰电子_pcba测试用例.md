# STM32F429 隆丰电子 PCBA 测试用例实施方案

> 本文档是一个具体客户项目的落地方案，用于验证《pcba_sdk产品定义说明.md》与
> 《PCBA测试SDK实施方案.md》所定架构在真实项目场景下是否可执行。项目原始需求
> 来自仓库根目录 `实施计划.txt`。本文档只覆盖"如何用现有 SDK 架构实现这一个
> 项目"，不重复两份顶层文档已经讲清楚的架构决策。

## 一、项目背景

客户（隆丰电子）有一款 PCBA，主芯片 STM32F429，需要我方提供测试服务：

- 电机控制：FOC 算法（SVPWM 调制 + Park/Clarke 变换 + PI 调节器），电流反馈
  （ADC）+ 转速反馈（编码器，GPIO 中断）
- 显示屏：RGB888（STM32F429 LTDC 并行接口）
- 外部 SPI Flash（NOR，型号待客户确认）
- RGB 三色 LED（PWM 调光）
- USB（OTG FS）
- 光照度传感器：BH1750（I2C 接口）

交付形式：静态库 `.a`，客户链接进自己的固件工程，配合我方测试治具完成产线测试。

## 二、芯片选型与工具链确认（项目启动前必须拿到的信息）

| 项 | 内容 | 状态 |
|---|---|---|
| 芯片型号 | STM32F429ZIT6（Cortex-M4，180MHz，2MB Flash，256KB RAM） | 已知（沿用仓库既有 `user/board/stm32f429_customer_a` 参考案例的选型） |
| 客户工具链 | 待客户确认：GCC(`arm-none-eabi-`) / Keil(armcc\|armclang) / IAR(iccarm)，含精确版本号 | **待确认** |
| 客户 float-abi/FPU 设置 | 待客户确认，需与我方编译静态库时的设置逐项对齐 | **待确认** |
| 客户固件运行模式 | 裸机 / RTOS（哪种） | 沿用参考案例：RT-Thread |
| 测试点硬件预留 | 治具顶针需要接触的测试信号，需与硬件设计同步确认 | **待确认** |

本文档下面的"编译验证"章节，在客户工具链信息到位前，只能用本环境实际具备的
`arm-none-eabi-gcc` 验证 GCC 路径，Keil/IAR 路径需要客户提供工具链后另行验证，
这一点在第七节会再次明确说明，不在这里预先声称已验证。

## 三、目录与文件规划

在现有仓库结构基础上，本项目涉及以下目录：

```
zc_target_pcba_sdk/
├── soc_chip/arm/st/stm32f4xx/         # 复用，已有真实驱动，不为本项目修改
│   └── drv/{drv_gpio,drv_pwm,drv_adc,drv_i2c,drv_spi,drv_usb,drv_lcd}.c
│
├── mod_comp/motor/                    # 本项目新增实现（此前为空文件）
│   ├── zc_bl_motor_comp.c/.h          # FOC 电机测试逻辑
│   └── (数学变换与 PI 调节器实现在 .c 内部，规模较小，不单独拆文件)
│
├── mod_comp/sensor/                   # 本项目新增实现
│   └── zc_light_comp.c/.h             # BH1750 光照传感器逻辑（新增分类）
│
├── mod_comp/sensor/Kconfig            # 追加 ZC_LIGHT_COMP_EN 配置项
├── mod_comp/sensor/SConscript         # 追加对应编译条件
│
└── user/board/stm32f429_longfeng/     # 本项目专属，全新建
    ├── board_config.h                 # 引脚配置表（真值来源，手工维护）
    ├── board_config.md                # 自动生成的可读存档（勿手改）
    ├── board.c/.h                     # 时钟树 + GPIO 初始化（复用参考案例结构）
    ├── board_app.c                    # 组装并注册所有 mod_comp 组件
    ├── Kconfig
    └── SConscript
```

`user/board/stm32f429_customer_a/` 是仓库已有的同芯片参考案例，本项目的
`board.c`/`board.h` 直接照其结构复用（时钟配置、GPIO 初始化模式一致），
`board_config.h` 的引脚表按隆丰电子的真实分配重新填写，两个客户目录彼此独立，
互不影响，方便后续同时维护多个客户项目。

**关于本文档与此前两份顶层文档的关系需要澄清一点**：《PCBA测试SDK实施方案.md》
里描述的 `test_svc/` 核心库（`zc_test_service_poll`/`zc_port_ops_t`/测试项注册
表/通信协议）目前还未实现，是下一阶段要做的独立工作。本项目按用户在
`实施计划.txt` 里给出的原始需求实现，走的是仓库当前已经成型的
`mod_comp/` 直接调用 `zc_*_api.h` 这条路径（与仓库里已有的
`user/board/stm32f429_customer_a` 参考案例一致的路径），不等待 `test_svc/`
落地。等 `test_svc/` 完成后，`mod_comp/` 里本项目新增的这些测试逻辑需要按
《PCBA测试SDK实施方案.md》第 7.1 节的方式改造为调用 `zc_port_ops_t`，这是一
项已知的后续技术债，此处如实记录，不隐藏。

## 四、GPIO 配置方式

沿用仓库已有并且已在参考案例中验证过的方式：**C 头文件宏定义作为真值来源
（`board_config.h`），配合 `tools/gen_board_config_table.py` 生成可读 Markdown
存档（`board_config.md`）**，不使用 menuconfig 承载具体引脚号。

理由（与此前讨论结论一致，此处不重复展开）：引脚分配是单板硬件事实，不是运行
时可切换的选项；menuconfig 的树状交互不适合表达带 AF 编号、频率、备注的密集引
脚表；新客户项目只需复制一份 `board_config.h` 改引脚号，比在 menuconfig 里逐项
选快得多。

引脚配置表用于本项目的存档记录（具体数值待客户/硬件工程师确认后填入
`board_config.h`，此处列出结构占位）：

| 功能分组 | 涉及引脚 | 说明 |
|---|---|---|
| 电机 PWM（TIM1 互补输出） | UH/UL/VH/VL/WH/WL 共 6 个 | 参照参考案例的 PE8-PE13 分配，需与客户确认是否复用 |
| 电机电流采样（ADC 注入通道） | Ia/Ib/Ic/Vbus 共 4 个 | 参照参考案例的 PC0-PC3 分配 |
| 编码器接口（TIM2） | 编码器 A/B 相共 2 个 | 参照参考案例的 PA0/PA1 分配 |
| 电机使能/故障 | 使能输出 + 故障中断输入 | 参照参考案例的 PD10/PD11 分配 |
| LTDC RGB888 | HSYNC/VSYNC/DE/CLK + R[7:2]/G[7:2]/B[7:2] 共 18 根信号线 | 需按隆丰电子实际屏幕接口重新核对，参考案例的分配含 2 处历史遗留冲突已在其自身文档中修正，本项目不能直接照抄，须重新走一遍引脚冲突核查 |
| SPI Flash | SCK/MISO/MOSI/CS 共 4 个 | 参照参考案例的 SPI5/PF6-PF9 分配 |
| RGB LED（TIM3 PWM） | R/G/B 共 3 个通道 | 参照参考案例的 PB4/PB5/PC8 分配 |
| USB OTG FS | DM/DP（芯片固定引脚，不可更改）+ VBUS 检测 | STM32F429 硬件固定 PA11/PA12 |
| BH1750（I2C） | SCL/SDA 共 2 个 | 参照参考案例的 PB6/PB7 分配 |

**必须提醒的一点**：上表"参照参考案例"的分配，是仓库里已有的另一个客户
（`stm32f429_customer_a`）的引脚方案，隆丰电子的实际硬件极可能采用不同布局
（哪怕主芯片一样），绝不能不经核实直接照搬到隆丰电子的 `board_config.h`
里——这里列出仅作为"这一类信号大致需要多少引脚、涉及哪些外设时钟域"的工作量
参考，正式引脚号必须来自客户提供的原始资料或双方共同确认的硬件设计文档。

## 五、驱动路径选择（每个外设走哪条实现路径）

按《PCBA测试SDK实施方案.md》第2节确定的两条路径（客户桥接 / SDK自带驱动），
逐外设决定：

| 外设 | 建议路径 | 理由 |
|---|---|---|
| 电机 PWM/ADC/编码器 | SDK 自带驱动（`soc_chip/arm/st/stm32f4xx/drv/{drv_pwm,drv_adc}.c`） | FOC 对 PWM 中心对齐、死区、ADC 注入同步采样有精确时序要求，客户现有电机驱动大概率不满足测试场景的采样时点要求，交给 SDK 直接接管风险更低 |
| LCD（LTDC） | SDK 自带驱动（`drv_lcd.c`） | 客户固件通常不会给测试治具单独暴露 LCD 底层驱动接口 |
| SPI Flash | 视客户情况：如客户固件已有 Flash 驱动且愿意开放调用入口，走客户桥接；否则走 SDK 自带 `drv_spi.c` | 待客户确认后拍板，此处先按"SDK 自带"规划，预留切换空间 |
| RGB LED PWM | SDK 自带驱动（`drv_pwm.c`） | 简单外设，直接接管成本低 |
| USB | SDK 自带驱动（`drv_usb.c`），复用其 CDC 环形缓冲实现 | 客户固件如果本身也用 USB，需要在交付检查清单里核实是否会与测试库抢占同一 USB 外设实例 |
| BH1750（I2C） | SDK 自带驱动（`drv_i2c.c`） | 简单外设，直接接管成本低 |

**风险提示（对应产品定义说明第八节"风险一"）**：本项目选择让 SDK 自带驱动接
管 PWM/ADC/I2C/SPI/USB/LCD 共 6 类外设，意味着交付前必须逐一核对客户固件源码
中是否存在与 `drv_pwm.c`/`drv_adc.c`/`drv_i2c.c`/`drv_spi.c`/`drv_usb.c`/
`drv_lcd.c` 里定义的中断服务函数同名的符号（例如 `OTG_FS_IRQHandler`、
`TIM1_UP_TIM10_IRQHandler` 等），这一步是第七节交付前检查清单的强制项，不能省略。

## 六、实现步骤（按依赖顺序）

1. 芯片选型确认：menuconfig 中 `Soc Chip Select → ARM Architecture series →
   ST Microelectronics → STM32F4xx → STM32F429x`。
2. 工具链选型确认：menuconfig 中 `Develop tools select`，按客户提供的信息选定
   GCC/Keil/IAR 分支并填写路径/版本。
3. 建 `user/board/stm32f429_longfeng/board_config.h`，把客户确认后的真实引脚
   表转换为宏定义。
4. 跑 `tools/gen_board_config_table.py` 生成 `board_config.md` 存档。
5. 写 `board.c`/`board.h`：时钟树配置（HSE 频率待客户确认，参考案例假定
   8MHz/180MHz，需核实隆丰电子板载晶振规格是否一致）+ 各外设 GPIO 初始化。
6. 逐一实现 `mod_comp/` 测试逻辑：
   - `mod_comp/motor/zc_bl_motor_comp.c`：FOC 状态机、Clarke/Park/逆Park 变换、
     SVPWM 占空比计算、电流环+速度环 PI 调节器，通过 `zc_pwm_api.h`/
     `zc_adc_api.h`/`zc_gpio_api.h` 访问硬件。
   - `mod_comp/sensor/zc_light_comp.c`：BH1750 初始化、单次/连续测量模式切换、
     原始值转 lux，通过 `zc_i2c_api.h` 访问硬件。
   - LCD/SPI Flash/RGB LED/USB 的测试逻辑：本项目规模较小，暂不新建独立
     `mod_comp` 子模块，直接在 `board_app.c` 里用 `zc_lcd_api.h`/`zc_spi_api.h`/
     `zc_pwm_api.h`/`zc_usb_api.h` 编写测试序列（后续如需沉淀为可复用组件，
     再迁移进 `mod_comp/soc_peripheral/` 对应的空文件）。
7. `board_app.c` 组装所有测试逻辑的初始化调用。
8. 编译验证（第七节）。
9. menuconfig 验证（第七节）。

## 七、编译与配置验证

### 7.1 本环境实际可验证的范围（如实说明，不夸大）

本环境（用于开发/验证这套 SDK 的沙箱）实际安装的工具链：

- `arm-none-eabi-gcc`（GNU Arm Embedded Toolchain 10.3.1）—— 可用，本次验证走这条路径
- Keil（armcc/armclang）—— **未安装，本环境无法验证**
- IAR（iccarm）—— **未安装，本环境无法验证**
- RISC-V GCC —— 未安装（本项目芯片是 ARM，不涉及）

因此本文档第七节的编译验证结果，只能证明"用 GCC 路径、且暂不接入
Keil/IAR/RISC-V 修复"的当前配置系统能否正确解析 Kconfig 并跑通编译链接。
Keil/IAR 路径的验证需要在具备相应授权工具链的机器上另行执行，交付前必须补做，
不能因为本环境验证通过就认为三种工具链都已确认无误。

### 7.2 编译验证记录

（本节将在实现完成后，用实际命令输出结果填充，不预先编写"应该通过"的断言。）

### 7.3 menuconfig 验证记录

（本节将在实现完成后，用实际执行结果填充：确认新增的 `ZC_LIGHT_COMP_EN`、
`BOARD_STM32F429_LONGFENG` 等配置项能否在 menuconfig 中正确展现和选中。）

## 八、交付物清单（按产品定义说明第十一节的交付包结构套用本项目）

```
隆丰电子_stm32f429_测试库_v1.0/
├── lib/
│   └── libzc_target_gcc.a          # 待客户确认工具链后可能需要额外的
│                                      libzc_target_armcc.a / libzc_target_iar.a
├── include/
│   └── （客户集成需要的最小头文件集合，具体清单待 test_svc 层落地后确定；
│         本阶段暂以 zc_*_api.h 中与本项目相关的子集顶替）
├── board_config.md                 # 本项目引脚分配存档
├── 集成说明.md                     # 客户工程师接线步骤
└── 交付检查清单.md                 # 中断向量核对结果、ABI一致性核对记录等
```

不交付部分：`mod_comp/` 测试逻辑源码、`soc_chip/` 驱动源码、治具固件、上位机
软件——与产品定义说明第十一节的原则一致。

## 九、待客户确认事项汇总（阻塞项，未确认前无法定稿引脚表和工具链参数）

1. 精确工具链品牌、版本号、float-abi/FPU 设置
2. 客户固件运行模式（裸机/RTOS，具体哪种）
3. 真实引脚分配表（不能照搬本文档第四节列出的"参考案例"引脚）
4. LTDC 屏幕分辨率、时序参数、实际数据线引脚分配
5. SPI Flash 具体型号
6. 电机参数（极对数、编码器线数、分流电阻、电流采样放大倍数等，FOC 调参必需）
7. USB 用途确认（客户固件是否也使用 USB，是否存在资源冲突）
8. 测试点硬件预留位置（治具顶针接触点）
