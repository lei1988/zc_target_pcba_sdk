# ESP32 SPI 驱动与 EEPROM 外设技术链分析

> 基于 `espressif/esp-idf` 开源仓库 (https://github.com/espressif/esp-idf)
> 分析示例: `examples/peripherals/spi_master/hd_eeprom`

---

## 目录

1. [总览：SPI 驱动技术链](#总览spi-驱动技术链)
2. [应用层：spi_eeprom_main.c](#应用层spi_eeprom_mainc)
3. [设备驱动层：spi_eeprom.c](#设备驱动层spi_eepromc)
4. [SPI 主驱动层：spi_master.c](#spi-主驱动层spi_masterc)
5. [SPI HAL 层：spi_hal.h](#spi-hal-层spi_halh)
6. [SPI LL 层：spi_ll.h](#spi-ll-层spi_llh)
7. [寄存器层：spi_reg.h](#寄存器层spi_regh)
8. [完整调用链路图](#完整调用链路图)
9. [代码路径索引](#代码路径索引)

---

## 总览：SPI 驱动技术链

```
┌─────────────────────────────────────────────────────────────────────┐
│  【应用层】examples/peripherals/spi_master/hd_eeprom/main/             │
│  spi_eeprom_main.c                                                    │
│  ├── spi_bus_initialize()        ← 初始化 SPI 总线                    │
│  ├── spi_bus_add_device()        ← 添加设备到总线                     │
│  ├── spi_eeprom_init()           ← 设备初始化（时钟、CS、中断）        │
│  ├── spi_eeprom_write_enable()   ← 发送写使能命令                      │
│  ├── spi_eeprom_write()          ← 写入数据                            │
│  ├── spi_eeprom_read()           ← 读取数据                            │
│  └── spi_eeprom_deinit()         ← 清理资源                            │
└───────────────────────────────┬─────────────────────────────────────┘
                                ▼
┌──────────────────────────────────────────────────────────────────────┐
│  【设备驱动层】examples/../components/eeprom/spi_eeprom.c              │
│  ├── spi_device_polling_transmit()   ← 同步 SPI 传输                  │
│  ├── spi_device_acquire_bus()        ← 占用 SPI 总线                  │
│  ├── spi_device_release_bus()        ← 释放 SPI 总线                  │
│  └── CS 引脚手动控制 + MISO 忙检测   ← EEPROM 特有协议逻辑            │
└───────────────────────────────┬──────────────────────────────────────┘
                                ▼
┌──────────────────────────────────────────────────────────────────────┐
│  【SPI 主驱动层】esp_driver_spi/src/gpspi/spi_master.c (1894 行)       │
│  ├── spi_device_polling_transmit()   ← 入口（行 1449）                │
│  ├── spi_device_polling_start()      ← 填充寄存器、启动传输           │
│  ├── poll_transmit()                 ← 传输状态机                    │
│  └── spi_intr()                      ← 中断处理（异步模式）           │
└───────────────────────────────┬──────────────────────────────────────┘
                                ▼
┌──────────────────────────────────────────────────────────────────────┐
│  【SPI HAL 层】esp_hal_gpspi/include/hal/spi_hal.h                     │
│  ├── spi_hal_setup_device()          ← 硬件配置                      │
│  ├── spi_hal_setup_trans()           ← 传输参数设置                  │
│  ├── spi_hal_prepare_data()          ← 数据准备                      │
│  ├── spi_hal_user_start()            ← 启动传输                      │
│  └── spi_hal_get_usr_flags()         ← 读取用户标志                  │
└───────────────────────────────┬──────────────────────────────────────┘
                                ▼
┌──────────────────────────────────────────────────────────────────────┐
│  【SPI LL 层】esp_hal_gpspi/esp32s3/include/hal/spi_ll.h              │
│  ├── spi_ll_set_clk_div()            ← 设置时钟分频                  │
│  ├── spi_ll_set_command()            ← 设置命令位                    │
│  ├── spi_ll_set_addr_bitlen()        ← 设置地址位长度                │
│  ├── spi_ll_get_dma_out_eof()        ← DMA 完成标志                  │
│  └── spi_ll_set_mosi_dlen()          ← MOSI 数据长度                 │
└───────────────────────────────┬──────────────────────────────────────┘
                                ▼
┌──────────────────────────────────────────────────────────────────────┐
│  【寄存器层】soc/esp32s3/register/soc/spi_reg.h (硬件操作)             │
│  ├── SPI_CMD_REG(i)                  ← 命令寄存器 (偏移 0x00)         │
│  ├── SPI_CLOCK_REG(i)                ← 时钟分频 (偏移 0x0C)           │
│  ├── SPI_USER_REG(i)                 ← 用户配置 (偏移 0x10)           │
│  ├── SPI_MOSI_DLEN_REG(i)            ← MOSI 数据长度 (偏移 0x38)      │
│  ├── SPI_W0_REG(i)                   ← 数据 FIFO (偏移 0x98)          │
│  └── SPI_DMA_CONF_REG(i)             ← DMA 配置                      │
└──────────────────────────────────────────────────────────────────────┘
```

---

## 应用层：spi_eeprom_main.c

```c
文件: examples/peripherals/spi_master/hd_eeprom/main/spi_eeprom_main.c
功能: 通过 SPI 半双工模式读写 AT932C46D EEPROM

void app_main(void)
{
    // ====== 步骤 1: 初始化 SPI 总线 ======
    spi_bus_config_t buscfg = {
        .miso_io_num = 13,      // MISO 引脚
        .mosi_io_num = 12,      // MOSI 引脚
        .sclk_io_num = 11,      // SCLK 引脚
        .quadwp_io_num = -1,    // 不使用 Quad WP
        .quadhd_io_num = -1,    // 不使用 Quad HD
        .max_transfer_sz = 32,  // 最大传输字节
    };
    ret = spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO);

    // ====== 步骤 2: 初始化 EEPROM 设备 ======
    eeprom_config_t eeprom_config = {
        .cs_io = 10,            // CS 引脚（手动控制）
        .host = SPI2_HOST,      // SPI 主机
        .miso_io = 13,          // MISO 用于读取忙信号
    };
    spi_eeprom_init(&eeprom_config, &eeprom_handle);

    // ====== 步骤 3: EEPROM 操作 ======
    spi_eeprom_write_enable(eeprom_handle);   // 写使能命令
    spi_eeprom_write(eeprom_handle, 0, 'H');  // 写入字节
    spi_eeprom_read(eeprom_handle, 0, &data); // 读取字节
}
```

关键硬件连接：

```
ESP32-S3                    AT932C46D EEPROM
┌─────────┐                ┌──────────────┐
│  GPIO12 │── MOSI ───────▶│ DI           │
│  GPIO13 │── MISO ◀───────│ DO           │
│  GPIO11 │── SCLK ───────▶│ SK           │
│  GPIO10 │── CS ─────────▶│ CS           │
└─────────┘                └──────────────┘
```

---

## 设备驱动层：spi_eeprom.c

```c
文件: examples/peripherals/spi_master/hd_eeprom/components/eeprom/spi_eeprom.c
功能: AT932C46D EEPROM 驱动（339 行）

驱动设计要点：

1️⃣ 设备初始化 - spi_eeprom_init()
   ├── 分配设备上下文 eeprom_context_t
   ├── 配置 spi_device_interface_config_t:
   │     .command_bits = 10          ← EEPROM 使用 10 位命令
   │     .clock_speed_hz = 1MHz      ← 最高 1MHz
   │     .mode = 0                   ← SPI Mode 0 (CPOL=0, CPHA=0)
   │     .spics_io_num = -1          ← CS 由软件手动控制
   │     .flags = HALFDUPLEX | POSITIVE_CS
   │     .pre_cb = cs_high           ← 传输前拉高 CS
   │     .post_cb = cs_low           ← 传输后拉低 CS
   │     .input_delay_ns = 520ns     ← EEPROM 数据延迟半时钟输出
   └── spi_bus_add_device()          ← 注册设备到 SPI 总线

2️⃣ 写操作流程 - spi_eeprom_write()
   ├── spi_device_acquire_bus()      ← 占用总线（防止并发）
   ├── spi_transaction_t t = {
   │     .cmd = CMD_WRITE | addr,    ← 10 位命令
   │     .length = 8,                ← 8 位数据
   │     .tx_data = {data},          ← 要写入的数据
   │     .flags = SPI_TRANS_USE_TXDATA
   │   }
   ├── spi_device_polling_transmit() ← 同步传输
   ├── eeprom_wait_done()            ← 等待写入完成（5ms 超时）
   └── spi_device_release_bus()      ← 释放总线

3️⃣ 忙信号检测 - eeprom_wait_done()
   EEPROM 写入后需要等待完成，通过检测 MISO 引脚高电平判断：
   ├── 拉高 CS
   ├── 轮询 MISO 引脚电平 (最多 5ms)
   ├── MISO 高 → 写入完成
   └── 拉低 CS

4️⃣ 命令编码（AT932C46D 协议）
   CMD_READ  = 0b11_00_00000 | addr  (110 = 读命令)
   CMD_WRITE = 0b10_10_00000 | addr  (101 = 写命令)
   CMD_EWEN  = 0b10_01_10000         (写使能)
   CMD_EWDS  = 0b10_01_00000         (写禁止)
   CMD_ERASE = 0b11_10_00000 | addr  (擦除)
```

---

## SPI 主驱动层：spi_master.c

```c
文件: components/esp_driver_spi/src/gpspi/spi_master.c (1894 行)
功能: ESP32 SPI 主模式驱动核心

架构说明（文件头注释，行 7-80）:

三种工作模式：
  1. 中断模式：ISR + 队列，任务解耦
  2. 轮询模式：无 ISR，CPU 忙等，延迟更低
  3. 混合模式：总线锁定 + ISR 释放

核心函数：

1️⃣ spi_bus_initialize(host_id, bus_config, dma_chan)
   └── 行 432 附近
   ├── 配置 GPIO 矩阵（MISO/MOSI/SCLK 引脚路由）
   ├── 初始化 SPI 外设时钟
   ├── 分配 DMA 通道（如需要）
   ├── 初始化中断（如需要）
   └── 创建总线上下文 spi_host_t

2️⃣ spi_bus_add_device(host_id, dev_config, &handle)
   └── 行 432
   ├── 分配设备上下文 spi_device_t
   ├── 保存设备配置（时钟、模式、命令/地址位数）
   ├── 调用 spi_hal_setup_device() 配置硬件
   ├── 初始化 CS 引脚（自动或手动控制）
   └── 创建设备队列（中断模式）

3️⃣ spi_device_polling_transmit(handle, trans_desc)  ← 核心！
   └── 行 1449
   ├── spi_device_polling_start() → poll_prepare_transmit()
   │     ├── 填充 SPI_USER_REG  (CS_SETUP/HOLD 时序)
   │     ├── 填充 SPI_CLOCK_REG  (时钟分频)
   │     ├── 填充 SPI_MOSI_DLEN_REG (MOSI 数据长度)
   │     ├── 填充 SPI_W0_REG..SPI_W15_REG (FIFO 数据)
   │     ├── 填充 SPI_CMD_REG (命令位)
   │     └── 写 SPI_CMD_REG |= SPI_UPDATE 启动传输
   └── spi_device_polling_end()
         ├── 等待 SPI_CMD_REG 的传输完成位
         ├── 读取 SPI_W0_REG.. 获取接收数据
         └── 返回
```

传输时序：

```
         ┌───┐   ┌───┐   ┌───┐   ┌───┐   ┌───┐   ┌───┐
SCLK     ┘   └───┘   └───┘   └───┘   └───┘   └───┘   └───
     ────┬───────────────────┬───────────┬───────────────
SS   (CS) │                   │           │
          └───────────────────┘           └───────────────
     ────────────┬───────┬───────┬───────────────────────
MOSI            │ CMD   │ ADDR  │ DATA
     ────────────┴───────┴───────┴───────────────────────
     ────────────────────────────┬───────┬───────────────
MISO                            │ 0xFF  │ DATA
     ────────────────────────────┴───────┴───────────────
```

---

## SPI HAL 层：spi_hal.h

```c
文件: components/esp_hal_gpspi/include/hal/spi_hal.h
功能: SPI HAL 抽象层，封装通用配置逻辑

核心函数：

// 设备硬件配置
static inline void spi_hal_setup_device(spi_hal_context_t *hal, 
                                         const spi_hal_dev_config_t *dev)
{
    hal->hw->USER_REG  = dev->user;
    hal->hw->CLOCK_REG = dev->clk;
    hal->hw->CTRL_REG  = dev->ctrl;
    // 设置命令、地址、数据位长度
}

// 传输参数设置
static inline void spi_hal_setup_trans(spi_hal_context_t *hal,
                                        const spi_hal_trans_config_t *trans)
{
    spi_ll_set_command(hal->hw, trans->cmd, trans->cmd_bits);
    spi_ll_set_addr_bitlen(hal->hw, trans->addr_bits);
    spi_ll_set_mosi_dlen(hal->hw, trans->tx_bitlen);
    spi_ll_set_miso_dlen(hal->hw, trans->rx_bitlen);
}

// 填充 FIFO 数据
static inline void spi_hal_prepare_data(spi_hal_context_t *hal,
                                         const spi_hal_trans_config_t *trans)
{
    memcpy((void *)&hal->hw->W0_REG, trans->tx_buffer, trans->tx_bitlen/8);
}

// 启动 SPI 传输
static inline void spi_hal_user_start(spi_hal_context_t *hal)
{
    hal->hw->CMD_REG |= SPI_USR;  // 设置 USER 模式启动位
}
```

---

## SPI LL 层：spi_ll.h

```c
文件: components/esp_hal_gpspi/esp32s3/include/hal/spi_ll.h
功能: ESP32-S3 芯片特定的 SPI Low-Level 操作

每个芯片系列有独立的 LL 实现：
  - esp32/include/hal/spi_ll.h          (ESP32)
  - esp32s2/include/hal/spi_ll.h         (ESP32-S2)
  - esp32s3/include/hal/spi_ll.h         (ESP32-S3)  ← 本文分析的对象
  - esp32c3/include/hal/spi_ll.h         (ESP32-C3)  (RISC-V)
  - esp32c6/include/hal/spi_ll.h         (ESP32-C6)  (RISC-V)
  - esp32p4/include/hal/spi_ll.h         (ESP32-P4)  (RISC-V)

核心函数（ESP32-S3 版本）：

// 设置时钟分频
static inline void spi_ll_set_clk_div(spi_dev_t *hw, uint32_t n, uint32_t h, uint32_t l)
{
    // 寄存器映射:
    // SPI_CLOCK_REG(2) = (n << SPI_CLKCNT_N_S) |
    //                    (h << SPI_CLKCNT_H_S) |
    //                    (l << SPI_CLKCNT_L_S)
}

// 设置命令位
static inline void spi_ll_set_command(spi_dev_t *hw, uint16_t cmd, int bitlen)
{
    hw->USER2_REG = (cmd << SPI_USR_COMMAND_VALUE_S) |
                    ((bitlen-1) << SPI_USR_COMMAND_BITLEN_S);
}

// 设置 MOSI 数据位长度
static inline void spi_ll_set_mosi_dlen(spi_dev_t *hw, size_t bitlen)
{
    hw->MOSI_DLEN_REG = bitlen - 1;
}

// 设置 MISO 数据位长度
static inline void spi_ll_set_miso_dlen(spi_dev_t *hw, size_t bitlen)
{
    hw->MISO_DLEN_REG = bitlen - 1;
}
```

---

## 寄存器层：spi_reg.h

```c
文件: components/soc/esp32s3/register/soc/spi_reg.h
功能: ESP32-S3 SPI 硬件寄存器定义

SPI 寄存器基地址公式：
  #define REG_SPI_BASE(i) (0x60002000 + (i) * 0x1000)
  // SPI0(Flash): 0x60002000
  // SPI1(Flash): 0x60003000
  // SPI2(GPSPI): 0x60004000  ← 用户可用的 SPI
  // SPI3(GPSPI): 0x60005000  ← 用户可用的 SPI（S3 特有）

关键寄存器偏移：

┌─────────────────┬────────┬──────────────────────────────────┐
│ 寄存器名          │ 偏移    │ 功能                              │
├─────────────────┼────────┼──────────────────────────────────┤
│ SPI_CMD_REG(i)   │ 0x00   │ 命令寄存器 (SPI_USR 位启动传输)    │
│ SPI_ADDR_REG(i)  │ 0x04   │ 地址寄存器                        │
│ SPI_CTRL_REG(i)  │ 0x08   │ 控制寄存器 (DMA/CS 设置)          │
│ SPI_CLOCK_REG(i) │ 0x0C   │ 时钟分频 (CLKCNT_N/H/L)           │
│ SPI_USER_REG(i)  │ 0x10   │ 用户模式配置                      │
│ SPI_USER1_REG(i) │ 0x14   │ 数据位长度配置                    │
│ SPI_USER2_REG(i) │ 0x18   │ 命令位配置                        │
│ SPI_MOSI_DLEN(i) │ 0x38   │ MOSI 数据位长度                   │
│ SPI_MISO_DLEN(i) │ 0x3C   │ MISO 数据位长度                   │
│ SPI_W0_REG(i)    │ 0x98   │ 数据 FIFO 起始（W0-W15）          │
│ SPI_W1_REG(i)    │ 0x9C   │ 数据 FIFO                         │
│ SPI_W15_REG(i)   │ 0xD4   │ 数据 FIFO 结束（16 个 32 位字）   │
│ SPI_DMA_CONF_REG │ 0xC0   │ DMA 配置                          │
└─────────────────┴────────┴──────────────────────────────────┘

SPI_CMD_REG 关键位：
  #define SPI_USR (BIT(18))            ← 写 1 启动传输
  #define SPI_UPDATE (BIT(23))          ← 写 1 应用新配置

SPI_USER_REG 关键位：
  #define SPI_CS_SETUP (BIT(0))         ← CS 建立时间
  #define SPI_CS_HOLD  (BIT(1))         ← CS 保持时间
  #define SPI_USR_MOSI (BIT(11))        ← MOSI 使能
  #define SPI_USR_MISO (BIT(12))        ← MISO 使能
  #define SPI_USR_COMMAND (BIT(13))     ← 命令使能
  #define SPI_USR_ADDR (BIT(14))        ← 地址使能
  #define SPI_USR_DUMMY (BIT(15))       ← 空周期使能

SPI_USER2_REG 关键位：
  #define SPI_USR_COMMAND_VALUE  [15:0] ← 命令值
  #define SPI_USR_COMMAND_BITLEN [31:28] ← 命令位长度-1

完整传输流程：

时钟计算公式：
  f_SCLK = f_APB_CLK / (N + 1)
  其中 N = CLKCNT_N (SPI_CLOCK_REG[11:6])
  f_APB_CLK = 80MHz (ESP32-S3)
  → 要得到 1MHz: div = 80/1 - 1 = 79 (N = 39)

传输步骤（以 EEPROM READ 为例，10 位命令 + 8 位数据接收）：

  1. 设置 SPI_USER_REG:
     - SPI_USR_COMMAND | SPI_USR_MISO → 发送命令 + 接收数据
  2. 设置 SPI_USER1_REG:
     - MISO 数据长度 = 8-1 = 7
  3. 设置 SPI_USER2_REG:
     - 命令值 = 0x300 | addr (0b1100_000000)
     - 命令位长度 = 10-1 = 9
  4. 设置 SPI_CLOCK_REG:
     - CLKCNT_N = 39, CLKCNT_H = 19, CLKCNT_L = 19
  5. 写 SPI_CMD_REG |= SPI_UPDATE  → 加载配置到硬件
  6. 写 SPI_CMD_REG |= SPI_USR     → 启动传输
  7. 等待 SPI_CMD_REG.SPI_USR = 0  → 传输完成
  8. 读取 SPI_W0_REG → 获得接收的 8 位数据
```

---

## 完整调用链路图

```
【TASK LEVEL】 用户任务
  app_main()
    └── spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO)
    └── spi_bus_add_device(SPI2_HOST, &devcfg, &handle)
    └── spi_device_polling_transmit(handle, &trans_desc)
          │
【DRIVER LEVEL】 esp_driver_spi/src/gpspi/spi_master.c
          ├── poll_prepare_transmit()
          │     └── 填充 trans_desc 到 SPI 硬件寄存器
          ├── spi_hal_setup_device()
          │     └── 配置 SPI_USER_REG, SPI_CLOCK_REG, SPI_CTRL_REG
          ├── spi_hal_setup_trans()
          │     └── 设置命令/地址/数据位长度
          ├── spi_hal_prepare_data()
          │     └── 复制 TX 数据到 SPI_W0_REG..SPI_W15_REG
          ├── spi_hal_user_start()
          │     └── SPI_CMD_REG |= SPI_USR
          └── poll_wait_spi_done()
                └── while (SPI_CMD_REG & SPI_USR)
                      │
【HAL LEVEL】     esp_hal_gpspi
                      ├── spi_hal_setup_device(hw, dev_config)
                      │     └── 配置 SPI_USER/CLOCK/CTRL 寄存器
                      ├── spi_hal_setup_trans(hw, trans_config)
                      │     └── 调用 spi_ll_* 设置命令/地址/数据
                      └── spi_hal_prepare_data(hw, trans_config)
                            └── memcpy(hw->W0_REG, tx_buf, len)
                                  │
【LL LEVEL】      esp_hal_gpspi/esp32s3/include/hal/spi_ll.h
                                      ├── spi_ll_set_clk_div(hw, n, h, l)
                                      │     └── hw->CLOCK_REG = ((n)<<CLKCNT_N_S)|... 
                                      ├── spi_ll_set_command(hw, cmd, bits)
                                      │     └── hw->USER2_REG = (cmd<<VAL)|((bits-1)<<LEN)
                                      ├── spi_ll_set_mosi_dlen(hw, bits)
                                      │     └── hw->MOSI_DLEN_REG = bits-1
                                      └── spi_ll_set_miso_dlen(hw, bits)
                                            └── hw->MISO_DLEN_REG = bits-1
                                                  │
【REGISTER LEVEL】 soc/esp32s3/register/soc/spi_reg.h
                                                      ├── SPI_CLOCK_REG(2) = 0x6000400C
                                                      ├── SPI_USER_REG(2)  = 0x60004010
                                                      ├── SPI_CMD_REG(2)   = 0x60004000
                                                      └── SPI_W0_REG(2)    = 0x60004098
                                                            │
【HARDWARE】    ESP32-S3 GPSPI/SPI2 模块
                                                            ├── 产生 SCLK 时钟
                                                            ├── 驱动 MOSI 输出
                                                            ├── 采样 MISO 输入
                                                            └── 自动控制时序
```

---

## 代码路径索引

### 应用和设备驱动

| 文件 | 路径 | 作用 |
|------|------|------|
| 主程序 | `examples/peripherals/spi_master/hd_eeprom/main/spi_eeprom_main.c` | SPI EEPROM 读写示例 |
| EEPROM 驱动 | `examples/.../components/eeprom/spi_eeprom.c` | EEPROM 设备驱动（339行） |
| EEPROM 头文件 | `examples/.../components/eeprom/include/spi_eeprom.h` | API 声明 |

### SPI 主驱动层

| 文件 | 路径 | 作用 |
|------|------|------|
| SPI 主驱动 | `esp_driver_spi/src/gpspi/spi_master.c` | 核心传输逻辑（1894行） |
| SPI 公共代码 | `esp_driver_spi/src/gpspi/spi_common.c` | 总线初始化/GPIO配置 |
| SPI DMA | `esp_driver_spi/src/gpspi/spi_dma.c` | DMA 传输管理 |
| SPI 主头文件 | `esp_driver_spi/include/driver/spi_master.h` | 公共 API 声明 |

### SPI HAL 层

| 文件 | 路径 | 作用 |
|------|------|------|
| SPI HAL 接口 | `esp_hal_gpspi/include/hal/spi_hal.h` | HAL 抽象层（通用） |
| SPI 类型定义 | `esp_hal_gpspi/include/hal/spi_types.h` | 数据结构定义 |

### SPI LL 层（各芯片独立）

| 芯片 | 路径 | 架构 |
|------|------|------|
| ESP32 | `esp_hal_gpspi/esp32/include/hal/spi_ll.h` | Xtensa LX6 |
| ESP32-S2 | `esp_hal_gpspi/esp32s2/include/hal/spi_ll.h` | Xtensa LX7 |
| **ESP32-S3** | `esp_hal_gpspi/esp32s3/include/hal/spi_ll.h` | **Xtensa LX7** |
| ESP32-C3 | `esp_hal_gpspi/esp32c3/include/hal/spi_ll.h` | RISC-V |
| ESP32-C6 | `esp_hal_gpspi/esp32c6/include/hal/spi_ll.h` | RISC-V |
| ESP32-P4 | `esp_hal_gpspi/esp32p4/include/hal/spi_ll.h` | RISC-V |

### SPI 寄存器定义（各芯片独立）

| 芯片 | 路径 |
|------|------|
| ESP32 | `soc/esp32/register/soc/spi_reg.h` |
| ESP32-S2 | `soc/esp32s2/register/soc/spi_reg.h` |
| **ESP32-S3** | `soc/esp32s3/register/soc/spi_reg.h` |
| ESP32-C3 | `soc/esp32c3/register/soc/spi_reg.h` |
| ESP32-C6 | `soc/esp32c6/register/soc/spi_reg.h` |
| ESP32-P4 | `soc/esp32p4/register/hw_ver1/soc/spi_reg.h` |
| ESP32-P4(v3)| `soc/esp32p4/register/hw_ver3/soc/spi_reg.h` |

---

## 总结

ESP-IDF 的 SPI 驱动技术链分为 6 层：

1. **应用层**：调用 `spi_bus_initialize()` + `spi_device_polling_transmit()`
2. **设备驱动层**：封装 EEPROM 协议（命令编码、CS 手动控制、忙信号检测）
3. **SPI 主驱动层**：管理总线仲裁、中断/轮询/混合三种模式
4. **SPI HAL 层**：封装硬件配置逻辑（设备、传输、数据）
5. **SPI LL 层**：芯片特定的寄存器操作（每个芯片独立实现）
6. **寄存器层**：硬件寄存器偏移和位域定义

这种分层设计使得驱动层只需关注 SPI 协议逻辑，不需要关心底层硬件细节；
HAL/LL 层则负责将协议参数转换为具体的寄存器操作。