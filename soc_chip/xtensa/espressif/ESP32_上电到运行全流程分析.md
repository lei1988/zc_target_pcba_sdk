# ESP32 从芯片上电到 Hello World 全流程分析

> 基于 `espressif/esp-idf` 开源仓库 (https://github.com/espressif/esp-idf)
> 分析示例: `examples/get-started/hello_world`

---

## 目录

1. [总览：四大阶段](#总览四大阶段)
2. [阶段 0：硬件 Reset → ROM Bootloader](#阶段-0硬件-reset--rom-bootloader)
3. [阶段 1：Second Stage Bootloader](#阶段-1second-stage-bootloader)
4. [阶段 2：汇编向量表 → C 语言入口](#阶段-2汇编向量表--c-语言入口)
5. [阶段 3：C 语言系统初始化](#阶段-3c-语言系统初始化)
6. [阶段 4：应用层 Hello World](#阶段-4应用层-hello-world)
7. [驱动调用链（以 GPIO 为例）](#驱动调用链以-gpio-为例)
8. [关键文件路径索引](#关键文件路径索引)
9. [ESP-IDF 编译架构分层图](#esp-idf-编译架构分层图)

---

## 总览：四大阶段

```
┌─────────────────────────────────────────────────────────────────┐
│                    芯片上电 / Reset                               │
└────────────────────────┬────────────────────────────────────────┘
                         ▼
┌─────────────────────────────────────────────────────────────────┐
│  阶段 0: ROM Bootloader (芯片出厂内置，不可修改)                    │
│  - 初始化基础时钟 & 电压                                          │
│  - 检查 GPIO 确定启动模式 (SPI Flash / UART 下载)                  │
│  - 从 SPI Flash 0x0 偏移加载 Second Stage Bootloader               │
└────────────────────────┬────────────────────────────────────────┘
                         ▼
┌─────────────────────────────────────────────────────────────────┐
│  阶段 1: Second Stage Bootloader (Flash 中)                       │
│  源码: components/bootloader/                                     │
│  - 初始化 SPI Flash (DDR/QIO 模式配置)                             │
│  - 配置 Cache/MMU (将 Flash 映射到 CPU 地址空间)                    │
│  - 从分区表定位 app 分区                                           │
│  - 验证固件签名 (Secure Boot)                                      │
│  - 加载 app 镜像段到 IRAM/DRAM                                     │
│  - 跳转到应用程序入口 __start / call_start_cpu0                     │
└────────────────────────┬────────────────────────────────────────┘
                         ▼
┌─────────────────────────────────────────────────────────────────┐
│  阶段 2: 汇编向量表 → C 语言入口                                   │
│  源码: components/xtensa/xtensa_vectors.S                         │
│       components/esp_system/port/arch/xtensa/cpu_start.S         │
│  - _reset_vector / _vector_table 中断向量表设置                    │
│  - call_start_cpu0: 栈指针(SP)、Windowed ABI、BSS 清零            │
│  - call4 start_cpu0 → C 语言入口                                  │
└────────────────────────┬────────────────────────────────────────┘
                         ▼
┌─────────────────────────────────────────────────────────────────┐
│  阶段 3: C 语言系统初始化                                          │
│  源码: components/esp_system/startup.c                            │
│       components/esp_system/port/cpu_start.c                     │
│  - do_core_init(): CPU/MMU/Cache 初始化                           │
│  - __libc_init_array(): 全局构造函数                               │
│  - do_secondary_init(): 时钟/外设/FreeRTOS 初始化                  │
│  - esp_startup_start_app() → main_task() → app_main()             │
└────────────────────────┬────────────────────────────────────────┘
                         ▼
┌─────────────────────────────────────────────────────────────────┐
│  阶段 4: 应用层 Hello World                                       │
│  源码: examples/get-started/hello_world/main/hello_world_main.c   │
│  - printf("Hello world!") → UART0 串口输出                        │
│  - esp_chip_info() → 芯片特征信息                                 │
│  - esp_flash_get_size() → Flash 大小                              │
│  - esp_restart() → 软件复位                                       │
└─────────────────────────────────────────────────────────────────┘
```

---

## 阶段 0：硬件 Reset → ROM Bootloader

芯片上电或 Reset 后，首先执行芯片出厂内置的 **ROM Bootloader**。

```
ROM Bootloader 流程:
  ├── 1. 初始化内部 RC 振荡器（提供基础时钟）
  ├── 2. 初始化电压调节器
  ├── 3. 检测启动模式:
  │      - GPIO0 低电平 → UART 下载模式
  │      - GPIO0 高电平 → SPI Flash 启动模式
  ├── 4. SPI Flash 启动:
  │      - 配置 SPI 接口为基本模式 (40MHz, DIO)
  │      - 从 Flash 偏移 0x1000 处读取 Bootloader 镜像头
  │      - 校验镜像头中的 magic byte (0xE9)
  │      - 加载 Bootloader 段到 SRAM
  │      - 校验 Secure Boot 签名 (如果使能)
  └── 5. 跳转到 Bootloader 入口
```

**关键点**: ROM Bootloader 代码位于芯片内部 [MASK ROM](https://github.com/espressif/esp-idf/tree/master/components/esp_rom)，不可修改。

---

## 阶段 1：Second Stage Bootloader

Second Stage Bootloader 位于 Flash 中，由 ROM Bootloader 加载执行。

```
源码路径: components/bootloader/
关键文件:
  ├── bootloader_start.c     → 入口: call_start_cpu0() → bootloader_main()
  ├── bootloader_flash.c     → SPI Flash 初始化
  ├── bootloader_flash_config.c → Flash 配置
  └── bootloader_utility.c   → 分区表解析、固件加载

bootloader_main() 流程:
  ├── 1. esp_clk_init()     - 切换为 PLL 时钟 (80/160/240 MHz)
  ├── 2. uart_console_init() - 初始化调试串口
  ├── 3. spi_flash_init()    - 重新初始化 SPI Flash (DDR/QIO 全速)
  ├── 4. esp_mmu_init()      - 配置 MMU/Cache
  ├── 5. bootloader_utility_load_partition_table() - 读取分区表
  ├── 6. bootloader_load_app() - 加载 app 镜像:
  │      - 从 factory/ota_0 分区读取镜像
  │      - 校验 SHA256 校验和
  │      - 将 .text/.data/.rodata 段加载到对应的 SRAM 地址
  └── 7. 跳转到 app 入口地址
```

---

## 阶段 2：汇编向量表 → C 语言入口

### 2.1 Xtensa 中断向量表

```asm
文件: components/xtensa/xtensa_vectors.S

_vector_table:          @ 中断向量表基地址
  .org 0x00             @ Window Overflow 4
  .org 0x40             @ Window Underflow 4
  .org 0x80             @ Window Overflow 8
  .org 0xC0             @ Window Underflow 8
  .org 0x100            @ Window Overflow 12
  .org 0x120            @ Window Underflow 12
  .org 0x140            @ Level 2 中断 (中优先级)
  .org 0x180            @ Level 3 中断 (高优先级)
  .org 0x1C0            @ Level 4 中断 (NMI)
  .org 0x200            @ Level 5 中断 (调试)
  .org 0x240            @ NMI
  .org 0x280            @ Kernel Exception
  .org 0x2C0            @ User Exception
  .org 0x300            @ Double Exception
  .org 0x340            @ _reset_vector → call_start_cpu0
```

### 2.2 汇编启动代码 → C 语言

```asm
文件: components/esp_system/port/arch/xtensa/cpu_start.S

call_start_cpu0:
    movi    sp, _stack_sentry       @ 设置栈指针
    movi    a0, 0
    call0   cpu_start_cleanup       @ 清理 BSS 段
    call4   start_cpu0              @ 跳转到 C 语言入口
```

**关键**: `call4` 指令使用 Xtensa 的 Windowed ABI，寄存器窗口自动旋转。

### 2.3 链接脚本

```
文件: components/soc/esp32s3/ld/esp32s3.project.ld.in

各段内存地址分配:
  - IRAM (0x4037_0000 - 0x4037_FFFF)  → 中断向量表 + 关键代码
  - DRAM (0x3FC8_0000 - 0x3FCE_0000)  → 数据段
  - Flash 映射空间 → MMU/Cache 映射到地址空间
```

---

## 阶段 3：C 语言系统初始化

### 3.1 start_cpu0() 主流程

```
文件: components/esp_system/startup.c:188 → start_cpu0_default()

start_cpu0() {
  ├── 1️⃣ do_core_init()
  │      └── 触发 ESP_SYS_EVENT_SYSTEM_INIT_CORE 事件
  │           ├── esp_cpu_init()           → CPU 基础配置 (中断控制器等)
  │           ├── esp_mmu_init()           → MMU/Cache 初始化
  │           └── esp_rom_init()           → 映射 ROM 函数表
  │
  ├── 2️⃣ __libc_init_array()
  │      └── 执行 .init_array 段中的全局构造函数
  │            └── __do_global_ctors_1() (C++ 异常框架)
  │
  ├── 3️⃣ do_secondary_init()
  │      └── 触发 ESP_SYS_EVENT_SYSTEM_INIT_SECONDARY 事件
  │           ├── esp_clk_init()           → 时钟树初始化
  │           │    └── rtc_clk_init() → PLL 锁定, APB_CLK=80MHz
  │           ├── esp_timer_init()         → 系统滴答定时器 (1KHz)
  │           ├── uart_periph_init()       → UART 外设时钟使能
  │           ├── spi_flash_init()         → Flash 驱动初始化
  │           │    └── mspi_timing_tuning() → SPI 时序校准
  │           ├── nvs_flash_init()         → NVS 非易失存储
  │           ├── vfs_init()               → 虚拟文件系统
  │           ├── esp_netif_init()         → 网络接口 (可选)
  │           └── esp_event_init()         → 事件循环
  │
  └── 4️⃣ esp_startup_start_app()
         └── 创建 main_task (FreeRTOS 任务)
              └── main_task() 调用 app_main()
                   └── 这是用户的应用程序入口!
}
```

### 3.2 初始化事件注册机制

```
文件: components/esp_system/system_init_fn.txt

ESP-IDF 使用声明式初始化事件注册:

  ESP_SYS_EVENT_SYSTEM_INIT_CORE:
    ├── src/esp_cpu_init.c:esp_cpu_init
    └── src/esp_mmu_init.c:esp_mmu_init

  ESP_SYS_EVENT_SYSTEM_INIT_SECONDARY:
    ├── src/esp_clk_init.c:esp_clk_init
    ├── src/esp_timer_init.c:esp_timer_init
    ├── src/spi_flash_init.c:spi_flash_init
    ├── src/nvs_flash_init.c:nvs_flash_init
    └── ... (更多组件初始化)
```

---

## 阶段 4：应用层 Hello World

### 4.1 应用入口

```c
文件: examples/get-started/hello_world/main/hello_world_main.c

void app_main(void)
{
    // 1. 串口输出
    printf("Hello world!\n");

    // 2. 读取芯片信息
    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);
    // chip_info.model = CHIP_ESP32S3 (如果是 S3)
    // chip_info.cores = 2
    // chip_info.features = CHIP_FEATURE_WIFI_BGN | CHIP_FEATURE_BLE

    // 3. 读取 Flash 大小
    uint32_t flash_size;
    esp_flash_get_size(NULL, &flash_size);
    // flash_size = 8MB / 16MB

    // 4. 堆内存统计
    uint32_t heap = esp_get_minimum_free_heap_size();

    // 5. 延时后软件复位
    for (int i = 10; i >= 0; i--) {
        printf("Restarting in %d seconds...\n", i);
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
    esp_restart();
}
```

### 4.2 CMake 构建

```cmake
文件: examples/get-started/hello_world/CMakeLists.txt

cmake_minimum_required(VERSION 3.22)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# MINIMAL_BUILD 只包含 main 组件及其依赖
idf_build_set_property(MINIMAL_BUILD ON)
project(hello_world)
```

---

## 驱动调用链（以 GPIO 为例）

以 `gpio_set_level(GPIO_NUM_2, 1)` 为例，追踪从应用到硬件的完整路径：

```
层级     源码文件                                       作用
────────────────────────────────────────────────────────────────
 APP     examples/hello_world/main/                     用户代码
         └→ gpio_set_level(2, 1)
               │
DRIVER   components/esp_driver_gpio/src/gpio.c          公共 API
         ├── gpio_set_level(gpio_num, level)
         ├── esp_rom_gpio_connect_out_signal()  (睡眠唤醒配置)
         └── gpio_hal_set_level()
               │
HAL      components/hal/include/hal/gpio_hal.h          跨芯片 HAL
         └→ gpio_hal_set_level(hw, pin, level)
               │
LL       components/esp_hal_gpio/esp32s3/               芯片特定 LL
         └→ gpio_ll_set_level(hw, pin, 1)
               │
REG      components/soc/esp32s3/register/soc/gpio_reg.h 寄存器偏移
         └→ GPIO_OUT_W1TS_REG = (1 << 2)
               │
HW       硬件 GPIO 模块                                  电信号
         └→ ESP32-S3 GPIO2 引脚输出高电平
```

---

## 关键文件路径索引

### 启动流程文件

| 文件 | 作用 |
|------|------|
| `components/xtensa/xtensa_vectors.S` | Xtensa 中断向量表（86KB） |
| `components/esp_system/port/arch/xtensa/cpu_start.S` | 汇编启动 → start_cpu0 |
| `components/esp_system/startup.c` | C 入口: `start_cpu0()` → `app_main()` |
| `components/esp_system/port/cpu_start.c` | CPU 初始化（1035行） |

### SOC 寄存器定义文件

| 芯片 | 路径 |
|------|------|
| esp32 | `components/soc/esp32/register/soc/gpio_reg.h` |
| esp32s2 | `components/soc/esp32s2/register/soc/gpio_reg.h` |
| esp32s3 | `components/soc/esp32s3/register/soc/gpio_reg.h` |
| esp32c3 | `components/soc/esp32c3/register/soc/gpio_reg.h` |
| ... | ... |

### 驱动组件文件

| 外设 | Driver API | HAL LL | 寄存器 |
|------|-----------|--------|--------|
| GPIO | `esp_driver_gpio/include/driver/gpio.h` | `esp_hal_gpio/esp32s3/` | `soc/*/register/soc/gpio_reg.h` |
| UART | `esp_driver_uart/include/driver/uart.h` | `esp_hal_uart/esp32s3/include/hal/uart_ll.h` | `soc/*/register/soc/uart_reg.h` |
| SPI | `esp_driver_spi/include/driver/spi_master.h` | `esp_hal_gpspi/esp32s3/` | `soc/*/register/soc/spi_reg.h` |
| I2C | `esp_driver_i2c/include/driver/i2c_master.h` | `esp_hal_i2c/esp32s3/` | `soc/*/register/soc/i2c_reg.h` |
| LEDC/PWM | `esp_driver_ledc/include/driver/ledc.h` | `esp_hal_ledc/esp32s3/` | `soc/*/register/soc/ledc_reg.h` |
| ADC | `esp_adc/include/esp_adc/adc_oneshot.h` | `esp_hal_ana_conv/esp32s3/` | `soc/*/register/soc/apb_saradc_reg.h` |

---

## ESP-IDF 编译架构分层图

```
┌──────────────────────────────────────────────────────────────────┐
│  应用层 (Application)                                            │
│  examples/get-started/hello_world/main/hello_world_main.c        │
│  └→ app_main() 调用 gpio_set_level(), uart_write_bytes() 等     │
├──────────────────────────────────────────────────────────────────┤
│  驱动层 (esp_driver_*)                                            │
│  components/esp_driver_gpio/, esp_driver_uart/,                  │
│  esp_driver_spi/, esp_driver_i2c/, esp_driver_ledc/,             │
│  esp_adc/                                                        │
│  └→ 公共 API: gpio_set_level(), uart_write_bytes()               │
├──────────────────────────────────────────────────────────────────┤
│  HAL 抽象层 (esp_hal_*)                                           │
│  components/esp_hal_gpio/, esp_hal_uart/, esp_hal_gpspi/,        │
│  esp_hal_i2c/, esp_hal_ledc/, esp_hal_ana_conv/                  │
│  └→ 跨芯片通用接口: gpio_hal_set_level(), uart_hal_write()       │
├──────────────────────────────────────────────────────────────────┤
│  LL 底层 (hal/esp32s3/)                                            │
│  components/hal/esp32s3/, components/esp_hal_*/esp32s3/          │
│  └→ 芯片特定实现: gpio_ll_set_level(), uart_ll_tx_fifo_write()   │
├──────────────────────────────────────────────────────────────────┤
│  寄存器层 (soc/*/register/)                                        │
│  components/soc/esp32s3/register/soc/gpio_reg.h                  │
│  └→ 寄存器偏移宏: GPIO_OUT_W1TS_REG, UART_FIFO_REG(i)           │
├──────────────────────────────────────────────────────────────────┤
│  硬件层 (Hardware)                                                │
│  ESP32-S3 GPIO / UART / SPI / I2C / LEDC / ADC 模块              │
│  └→ 物理寄存器读写 → 电信号输出                                    │
└──────────────────────────────────────────────────────────────────┘
```

---

## 总结

1. **ROM Bootloader** → 从 Flash 加载 Second Stage Bootloader
2. **Second Stage Bootloader** → 从分区表加载 App 镜像
3. **汇编向量表** (`xtensa_vectors.S`) → `call_start_cpu0` (`cpu_start.S`)
4. **C 语言启动** (`startup.c`) → `start_cpu0()` → `do_core_init()` → `do_secondary_init()` → `esp_startup_start_app()`
5. **应用入口** → `main_task()` → `app_main()` → Hello World!