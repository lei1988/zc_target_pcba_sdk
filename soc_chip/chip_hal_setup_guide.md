# 芯片 HAL 适配指南

> **AI 执行规则**：用户说「按照 `soc_chip/chip_hal_setup_guide.md` 实现 {VENDOR} 的代码」时，
> 读取本文件 → 按第三章七步骤执行 → 参考第八章已完成的 ST 实现 → 不需要再向用户确认流程。
> 每次为新芯片厂商适配 SDK 时，严格按本模板逐步执行，不得跳过任何检查项。

---

## 一、适配前信息确认

在开始任何操作前，必须明确以下信息（向用户询问或从上下文推断）：

| 信息项 | 说明 | 示例 |
|--------|------|------|
| `{VENDOR}` | 厂商英文名（小写，用于目录名）| `nxp` / `ti` / `nordic` / `st` |
| `{VENDOR_BRAND}` | 厂商官方品牌名 | `NXP` / `Texas Instruments` / `Nordic` |
| `{ARCH}` | CPU 架构 | `arm` / `risc-v` / `mips` |
| `{CHIP_FAMILY_LIST}` | 该厂商需要适配的芯片系列列表 | `stm32f4xx stm32f7xx` |
| `{HAL_SOURCE}` | HAL 库来源 | GitHub URL / 官网下载 / 本地仓库 |
| `{CMSIS_SOURCE}` | CMSIS/设备头文件来源 | GitHub URL / 随 HAL 附带 |

---

## 二、标准目录结构

每个厂商的目录结构必须严格遵循以下模式，用实际值替换 `{VENDOR}` / `{CHIP_FAMILY}` 占位符：

```
soc_chip/
└── {ARCH}/
    └── {VENDOR}/                          ← 厂商根目录
        ├── Kconfig                        ← 厂商系列选择（必须创建）
        │
        ├── {CHIP_FAMILY_1}/               ← 每个芯片系列一个目录
        │   ├── Kconfig                    ← 该系列具体型号选择（必须创建）
        │   ├── SConscript                 ← 编译配置（必须创建）
        │   ├── {vendor}_hal_conf.h        ← HAL 配置头（如厂商 HAL 需要）
        │   ├── hal/                       ← 厂商官方 HAL 源码（下载填充）
        │   │   ├── Src/
        │   │   └── Inc/
        │   ├── cmsis/                     ← CMSIS 设备包（下载填充）
        │   │   ├── Include/               ← 设备头文件（{family}.h 等）
        │   │   └── Source/Templates/      ← 启动文件(.s) + 链接脚本(.ld/.icf)
        │   └── drv/                       ← 我们自己写的外设驱动适配层
        │       ├── drv_gpio.c
        │       ├── drv_uart.c
        │       ├── drv_spi.c
        │       ├── drv_i2c.c
        │       ├── drv_adc.c
        │       ├── drv_pwm.c
        │       ├── drv_timer.c
        │       ├── drv_can.c
        │       ├── drv_dac.c
        │       ├── drv_i2s.c
        │       ├── drv_sdio.c
        │       ├── drv_usb.c
        │       └── drv_lcd.c
        │
        └── {CHIP_FAMILY_2}/               ← 下一个系列（结构相同）
            └── ...
```

`soc_perip/include/` 下的接口头文件**所有厂商共用，不重复创建**：

```
soc_perip/include/
├── zc_pin_def.h      ← 引脚编码 ZC_PIN(port, pin)
├── zc_gpio_api.h
├── zc_uart_api.h
├── zc_spi_api.h
├── zc_i2c_api.h
├── zc_adc_api.h
├── zc_pwm_api.h
├── zc_timer_api.h
├── zc_can_api.h
├── zc_dac_api.h
├── zc_i2s_api.h
├── zc_sdio_api.h
├── zc_usb_api.h
└── zc_lcd_api.h
```

> 若新厂商需要新增接口（现有 14 个不够用），在 `soc_perip/include/` 补充新的 `zc_{perip}_api.h`。

---

## 三、执行步骤清单

### Step 1 — 创建目录结构

```bash
BASE=soc_chip/{ARCH}/{VENDOR}
for family in {CHIP_FAMILY_LIST}; do
    mkdir -p $BASE/$family/hal
    mkdir -p $BASE/$family/cmsis
    mkdir -p $BASE/$family/drv
done
```

### Step 2 — 验证/创建 CMSIS Core 公共目录

```bash
ls soc_chip/arm/cmsis_core/CMSIS/Core/Include/core_cm4.h 2>/dev/null || echo "需要下载 CMSIS Core"
```

若不存在，执行（ARM 架构公用）：

```bash
curl -L "https://github.com/STMicroelectronics/cmsis-core/archive/master.zip" -o /tmp/cmsis_core.zip
unzip -q /tmp/cmsis_core.zip -d /tmp/cmsis_tmp
cp -r /tmp/cmsis_tmp/*/. soc_chip/arm/cmsis_core/
```

### Step 3 — 下载厂商 HAL 库和 CMSIS 设备包

**方法 A：git submodule（推荐，需要 git 可用）**

```bash
git submodule add {HAL_REPO_URL}   soc_chip/{ARCH}/{VENDOR}/{CHIP_FAMILY}/hal
git submodule add {CMSIS_REPO_URL} soc_chip/{ARCH}/{VENDOR}/{CHIP_FAMILY}/cmsis
```

**方法 B：curl 下载（git 不可用时）**

```bash
SCRATCH=/private/tmp/vendor_hal_download
mkdir -p $SCRATCH

# 下载 HAL
curl -L "{HAL_ZIP_URL}" -o $SCRATCH/{family}_hal.zip
unzip -q $SCRATCH/{family}_hal.zip -d $SCRATCH/{family}_hal_tmp
inner=$(ls $SCRATCH/{family}_hal_tmp)
cp -r $SCRATCH/{family}_hal_tmp/$inner/. soc_chip/{ARCH}/{VENDOR}/{CHIP_FAMILY}/hal/

# 下载 CMSIS Device
curl -L "{CMSIS_ZIP_URL}" -o $SCRATCH/{family}_cmsis.zip
unzip -q $SCRATCH/{family}_cmsis.zip -d $SCRATCH/{family}_cmsis_tmp
inner=$(ls $SCRATCH/{family}_cmsis_tmp)
cp -r $SCRATCH/{family}_cmsis_tmp/$inner/. soc_chip/{ARCH}/{VENDOR}/{CHIP_FAMILY}/cmsis/

# 清理
rm -rf $SCRATCH/{family}_*
```

**下载后必须验证**（以下文件必须存在）：

| 文件 | 说明 |
|------|------|
| `hal/Src/{family}_hal_gpio.c` | GPIO HAL 源文件 |
| `hal/Src/{family}_hal_uart.c` | UART HAL 源文件 |
| `hal/Inc/{family}_hal.h` | HAL 主头文件 |
| `cmsis/Include/{family}.h` | 设备家族主头文件 |
| `cmsis/Include/{specific_device}.h` | 具体型号寄存器定义 |
| `cmsis/Source/Templates/gcc/startup_*.s` | GCC 汇编启动文件 |
| `cmsis/Source/Templates/system_*.c` | SystemInit 函数 |

### Step 4 — 查阅 HAL API，记录关键差异

**在写任何 drv/ 代码前，必须先读 HAL 头文件，确认以下关键 API 的实际参数：**

```bash
# I2C 初始化字段（ClockSpeed vs Timing）
grep -n "ClockSpeed\|Timing\b" hal/Inc/{family}_hal_i2c.h | head -5

# ADC 初始化字段差异
grep -n "ClockPrescaler\|Resolution\|EOCSelection" hal/Inc/{family}_hal_adc.h | head -5

# GPIO 速度级别
grep -n "SPEED_FREQ\|GPIO_Speed" hal/Inc/{family}_hal_gpio.h | grep define | head -8

# CAN/FDCAN 区分
ls hal/Src/ | grep -i "can\|fdcan"

# SPI DataSize 宏名
grep -n "SPI_DATASIZE\|SPI_WORDLENGTH" hal/Inc/{family}_hal_spi.h | grep define | head -5
```

将差异记录在本文件末尾的「各系列关键 API 差异」章节。

### Step 5 — 编写 drv/ 驱动文件

每个芯片系列的 `drv/` 目录必须包含以下 **13 个文件**，每个文件必须实现对应 `soc_perip/include/zc_{perip}_api.h` 中声明的所有函数：

| 文件 | 必须实现的函数 | 注意事项 |
|------|--------------|---------|
| `drv_gpio.c` | `zc_gpio_init/deinit/write/read/toggle` | Port 时钟使能；速度级别宏名因芯片而异 |
| `drv_uart.c` | `zc_uart_init/deinit/send/recv/recv_byte` | 实例数量因系列而异；OverSampling 字段部分芯片无 |
| `drv_spi.c` | `zc_spi_init/deinit/transfer/send/recv` | 预分频器需按实际 APB 时钟计算 |
| `drv_i2c.c` | `zc_i2c_init/deinit/write_reg/read_reg/probe` | I2C v1 用 `ClockSpeed`；I2C v2 用 `Timing` 寄存器值 |
| `drv_adc.c` | `zc_adc_init/deinit/sample/sample_mv` | 部分芯片 ADC 无 `ClockPrescaler`/`Resolution` 字段 |
| `drv_pwm.c` | `zc_pwm_init/deinit/start/stop/set_freq/set_duty` | APB 时钟频率决定预分频计算 |
| `drv_timer.c` | `zc_timer_init/deinit/start/stop` + `zc_delay_ms/us` | 基本定时器编号因芯片而异 |
| `drv_can.c` | `zc_can_init/deinit/send/recv/filter_accept_all` | 有些厂商/系列用 FDCAN（API 完全不同于传统 CAN）|
| `drv_dac.c` | `zc_dac_init/deinit/set_value/set_mv` | 部分芯片无 DAC，写空桩并加 `#warning` |
| `drv_i2s.c` | `zc_i2s_init/deinit/send/recv` | 部分芯片 I2S 时钟源选项不同 |
| `drv_sdio.c` | `zc_sdio_init/deinit/get_card_info/read_blocks/write_blocks/erase` | 部分芯片无 SDIO，写空桩；新芯片可能叫 SDMMC |
| `drv_usb.c` | `zc_usb_init/deinit/cdc_send/cdc_recv/cdc_recv_byte/is_connected` | USB CDC 需要上层 USB Device 中间件配合 |
| `drv_lcd.c` | `zc_lcd_init/deinit/write_cmd/write_data/set_cursor/fill/draw_pixel/flush/backlight` | FSMC/SPI/LTDC 三种接口，按芯片支持情况实现 |

**对于该芯片系列不支持的外设**（如 F3 系列无 SDIO），写空桩：

```c
/* drv_sdio.c — {CHIP_FAMILY} 无此外设 */
#include "zc_sdio_api.h"
#ifdef BSP_USING_SDIO
#warning "{CHIP_FAMILY} does not have SDIO/SDMMC peripheral"
int zc_sdio_init(const zc_sdio_cfg_t *cfg)          { (void)cfg; return -1; }
int zc_sdio_deinit(uint8_t id)                       { (void)id; return -1; }
int zc_sdio_get_card_info(uint8_t id, zc_sdio_card_info_t *i) { return -1; }
int zc_sdio_read_blocks(uint8_t id, uint8_t *buf, uint32_t ba, uint32_t bc, uint32_t tm) { return -1; }
int zc_sdio_write_blocks(uint8_t id, const uint8_t *buf, uint32_t ba, uint32_t bc, uint32_t tm) { return -1; }
int zc_sdio_erase(uint8_t id, uint32_t sa, uint32_t ea, uint32_t tm) { return -1; }
#endif
```

### Step 6 — 创建 SConscript

参考以下模板，按实际填充 `{FAMILY}`、型号宏映射和 HAL 源文件列表：

```python
from building import *
import os

Import('ZCC_ROOT')
cwd  = GetCurrentDir()
src  = []
path = []

if GetDepend(['{CONFIG_CHIP_MACRO}']):   # e.g. SOC_STM32F4XX / SOC_MIMXRT1052

    # 1. 型号宏映射（Kconfig 选项 → 厂商 HAL 期望的宏名）
    CPPDEFINES = []
    if GetDepend(['{SPECIFIC_MODEL_KCONFIG}']): CPPDEFINES += ['{VENDOR_HAL_DEVICE_MACRO}']
    # ... 其余型号

    # 2. HAL 必选源文件（始终编入）
    hal_src_dir = cwd + '/hal/Src'
    if os.path.isdir(hal_src_dir):
        always = [
            '{family}_hal.c',
            '{family}_hal_rcc.c',
            '{family}_hal_cortex.c',
            '{family}_hal_pwr.c',
            '{family}_hal_flash.c',
            '{family}_hal_dma.c',
        ]
        for f in always:
            src += [hal_src_dir + '/' + f]

        # 3. 按 BSP_USING_xxx 条件编入对应 HAL 模块
        if GetDepend(['BSP_USING_GPIO']):  src += [hal_src_dir + '/{family}_hal_gpio.c']
        if GetDepend(['BSP_USING_UART']):  src += [hal_src_dir + '/{family}_hal_uart.c']
        if GetDepend(['BSP_USING_SPI']):   src += [hal_src_dir + '/{family}_hal_spi.c']
        if GetDepend(['BSP_USING_I2C']):   src += [hal_src_dir + '/{family}_hal_i2c.c']
        if GetDepend(['BSP_USING_ADC']):   src += [hal_src_dir + '/{family}_hal_adc.c']
        if GetDepend(['BSP_USING_PWM']) or GetDepend(['BSP_USING_TIMER']):
            src += [hal_src_dir + '/{family}_hal_tim.c']
        if GetDepend(['BSP_USING_CAN']):   src += [hal_src_dir + '/{family}_hal_can.c']  # 或 fdcan.c
        if GetDepend(['BSP_USING_DAC']):   src += [hal_src_dir + '/{family}_hal_dac.c']
        if GetDepend(['BSP_USING_I2S']):   src += [hal_src_dir + '/{family}_hal_i2s.c']
        if GetDepend(['BSP_USING_SDIO']):  src += [hal_src_dir + '/{family}_hal_sd.c']   # 或 sdmmc.c
        if GetDepend(['BSP_USING_USB']):   src += [hal_src_dir + '/{family}_hal_pcd.c',
                                                    hal_src_dir + '/{family}_ll_usb.c']

    # 4. 我们的驱动适配层
    if GetDepend(['BSP_USING_GPIO']):   src += ['drv/drv_gpio.c']
    if GetDepend(['BSP_USING_UART']):   src += ['drv/drv_uart.c']
    if GetDepend(['BSP_USING_SPI']):    src += ['drv/drv_spi.c']
    if GetDepend(['BSP_USING_I2C']):    src += ['drv/drv_i2c.c']
    if GetDepend(['BSP_USING_ADC']):    src += ['drv/drv_adc.c']
    if GetDepend(['BSP_USING_PWM']):    src += ['drv/drv_pwm.c']
    if GetDepend(['BSP_USING_TIMER']):  src += ['drv/drv_timer.c']
    if GetDepend(['BSP_USING_CAN']):    src += ['drv/drv_can.c']
    if GetDepend(['BSP_USING_DAC']):    src += ['drv/drv_dac.c']
    if GetDepend(['BSP_USING_I2S']):    src += ['drv/drv_i2s.c']
    if GetDepend(['BSP_USING_SDIO']):   src += ['drv/drv_sdio.c']
    if GetDepend(['BSP_USING_USB']):    src += ['drv/drv_usb.c']
    if GetDepend(['BSP_USING_LCD']):    src += ['drv/drv_lcd.c']

    # 5. 头文件搜索路径
    path = [
        cwd + '/hal/Inc',
        cwd + '/cmsis/Include',
        ZCC_ROOT + '/soc_chip/arm/cmsis_core/CMSIS/Core/Include',
        ZCC_ROOT + '/soc_chip/soc_perip/include',
        cwd,                            # {vendor}_hal_conf.h
    ]

group = DefineGroup('{CHIP_FAMILY}', src,
                    depend=['{CONFIG_CHIP_MACRO}'],
                    CPPPATH=path,
                    CPPDEFINES=CPPDEFINES)
Return('group')
```

### Step 7 — 完整性验证（必须执行）

```python
# 用 Python 脚本验证，避免 shell 变量展开问题
import os

chips   = ['{CHIP_FAMILY_1}', '{CHIP_FAMILY_2}']   # 替换为实际系列名
expected = ['drv_gpio.c','drv_uart.c','drv_spi.c','drv_i2c.c','drv_adc.c',
            'drv_pwm.c','drv_timer.c','drv_can.c','drv_dac.c','drv_i2s.c',
            'drv_sdio.c','drv_usb.c','drv_lcd.c']
base    = 'soc_chip/{ARCH}/{VENDOR}'

for chip in chips:
    drv_dir = os.path.join(base, chip, 'drv')
    actual  = os.listdir(drv_dir) if os.path.isdir(drv_dir) else []
    missing = [f for f in expected if f not in actual]
    print(f'【{chip}】{"✓ 全部齐全" if not missing else "✗ 缺少: " + str(missing)}')

    for f in expected:
        fpath = os.path.join(drv_dir, f)
        if not os.path.exists(fpath): continue
        content   = open(fpath, encoding='utf-8', errors='ignore').read()
        hal_calls = content.count('HAL_') + content.count('SDK_')  # 按厂商 API 前缀调整
        todo      = content.count('TODO')
        init_fn   = 'zc_' + f.replace('drv_','').replace('.c','') + '_init'
        tag = '⚠骨架' if (todo > 0 and hal_calls < 3) else '✓'
        print(f'  {tag} {f:16s} HAL调用:{hal_calls:3d}  {init_fn}:{"✓" if init_fn in content else "✗"}')
```

验证标准：

- 每个系列 **13 个 drv 文件全部存在**
- 每个文件 **HAL 调用数 ≥ 3**（空桩除外，空桩必须有 `#warning`）
- 每个文件包含 `zc_{perip}_init` 函数

---

## 四、引脚编码规范（所有厂商统一）

```c
/* soc_perip/include/zc_pin_def.h */
#define ZC_PIN(port, pin)  (((uint32_t)(port) << 8) | (uint32_t)(pin))
#define ZC_PIN_PORT(p)     (((p) >> 8) & 0xFF)   /* A=0, B=1, C=2, ... */
#define ZC_PIN_NUM(p)      ((p) & 0xFF)           /* 0~15 */
```

不同厂商的 Port 映射在各自 `drv_gpio.c` 中处理，对外接口统一。

---

## 五、常见跨厂商 HAL API 差异速查

| 外设 | 需要确认的关键点 |
|------|---------------|
| **GPIO** | 速度枚举名（`VERY_HIGH` / `HIGH` / `FULL`）；AF 配置是否独立于 GPIO init |
| **I2C** | `ClockSpeed`（旧 HAL v1）还是 `Timing` 寄存器（HAL v2）；实例数量 |
| **ADC** | 是否有 `ClockPrescaler`/`Resolution`/`EOCSelection`；SamplingTime 枚举名后缀 |
| **CAN** | 传统 CAN（`CAN_TxHeaderTypeDef.DLC`）还是 FDCAN（`FDCAN_TxHeaderTypeDef.DataLength`，直接用字节数） |
| **SDIO** | 外设名 `SDIO` 还是 `SDMMC1`；对应的 RCC 时钟使能宏 |
| **I2S** | 时钟源选项是否有 `I2S_CLOCK_PLL`（部分旧芯片只有 `SYSCLK`）|
| **UART** | 是否有 `OverSampling` 字段；实例数量（有些系列 UART4/5 独立于 USART1~3）|
| **SPI** | DataSize 枚举名（`SPI_DATASIZE_8BIT` / `SPI_WORDLENGTH_8BIT`）；APB 时钟值 |
| **PWM** | APB1/APB2 定时器时钟分配；高级定时器（TIM1/8）需要 `HAL_TIM_PWM_Start` 有 Break 使能 |

---

## 六、各厂商已完成适配记录

每完成一个厂商，在此处追加一条记录：

| 厂商 | 架构 | 已适配系列 | 完成日期 | 备注 |
|------|------|-----------|---------|------|
| ST（意法半导体）| ARM | F1/F2/F3/F4/F7/H7 | 2026-06-28 | H7 用 FDCAN；F7/H7 I2C 用 Timing 寄存器；详见 `st_hal_setup_record.bak.md` |

---

## 七、下次适配新厂商时的操作顺序

```
1. 填写「一、适配前信息确认」表格
2. 执行 Step 1～2（创建目录，确认 CMSIS Core）
3. 执行 Step 3（下载 HAL + CMSIS，并验证关键文件存在）
4. 执行 Step 4（读 HAL 头文件，记录 API 差异到本文末尾）
5. 执行 Step 5（编写 13 个 drv/ 文件）
6. 执行 Step 6（创建 SConscript）
7. 执行 Step 7（Python 验证脚本，确认全部 ✓）
8. 更新「六、各厂商已完成适配记录」
```

---

## 八、参考实现：ST STM32 系列（已完成）

> 以下是按本模板完成的第一个厂商，作为后续实现的参考。

### 8.1 基本信息

| 项 | 值 |
|----|-----|
| VENDOR | `st` |
| ARCH | `arm` |
| 已适配系列 | F1xx / F2xx / F3xx / F4xx / F7xx / Hxxx（6 个系列，78 个 drv 文件）|
| HAL 来源 | `https://github.com/STMicroelectronics/stm32{family}-hal-driver` |
| CMSIS Device 来源 | `https://github.com/STMicroelectronics/cmsis-device-{f1\|f4\|f7\|h7}` |
| CMSIS Core 来源 | `https://github.com/STMicroelectronics/cmsis-core`（master 分支）|
| 下载方式 | curl zip（因 Xcode License 问题无法用 git）|
| 参考代码路径 | `soc_chip/arm/st/stm32f4xx/drv/`（最完整的参考系列）|

### 8.2 ST 关键 API 差异（已验证）

**I2C 初始化字段**：

| 系列 | 字段 | I2C 版本 |
|------|------|---------|
| F1 / F2 / F4 | `ClockSpeed` + `DutyCycle` | v1 |
| F3 / F7 / H7 | `Timing`（32 位寄存器值，查 AN4235 或 CubeMX）| v2 |

F7 Timing 参考值（PCLK1=54MHz）：100kHz=`0x20404768`，400kHz=`0x6000030D`，1MHz=`0x00300617`

H7 Timing 参考值（PCLK1=120MHz）：100kHz=`0x307075B1`，400kHz=`0x00F07BFF`，1MHz=`0x00300818`

**ADC 初始化字段**：F1 无 `ClockPrescaler`/`Resolution`/`EOCSelection`；F4+ 有。F1 SamplingTime 宏后缀为 `_5`（如 `ADC_SAMPLETIME_55CYCLES_5`），F4 无后缀（如 `ADC_SAMPLETIME_56CYCLES`）。

**GPIO 速度**：F1 最高为 `GPIO_SPEED_FREQ_HIGH`（无 VERY_HIGH）；F1 需额外调用 `__HAL_RCC_AFIO_CLK_ENABLE()`。

**CAN**：F1~F7 为传统 CAN，`CAN_TxHeaderTypeDef` 含 `DLC` 字段（整数 0~8）。H7 改为 FDCAN，`FDCAN_TxHeaderTypeDef` 含 `DataLength` 字段（`FDCAN_DLC_BYTES_x` = 直接字节数，不移位）。

**SDIO**：F1/F2/F4 外设名 `SDIO`，时钟宏 `__HAL_RCC_SDIO_CLK_ENABLE()`。F7/H7 外设名 `SDMMC1`，时钟宏 `__HAL_RCC_SDMMC1_CLK_ENABLE()`。

**F3 无 SDIO 外设**，drv_sdio.c 为空桩（含 `#warning`）。

### 8.3 ST 型号宏映射（Kconfig → HAL 设备宏，F4 为例）

```python
if GetDepend(['STM32F407x']): CPPDEFINES += ['STM32F407xx']
if GetDepend(['STM32F429x']): CPPDEFINES += ['STM32F429xx']
if GetDepend(['STM32F446x']): CPPDEFINES += ['STM32F446xx']
# 其他型号同理，规律：Kconfig 名去 x 加 xx
```

### 8.4 SConscript 头文件路径（F4 为例）

```python
path = [
    cwd + '/hal/Inc',
    cwd + '/cmsis/Include',
    ZCC_ROOT + '/soc_chip/arm/cmsis_core/CMSIS/Core/Include',
    ZCC_ROOT + '/soc_chip/soc_perip/include',
    cwd,    # stm32f4xx_hal_conf.h
]
```

### 8.5 待完成项

- [ ] F1/F2/F3/F7/H7 的 SConscript 和 `_hal_conf.h`（仅 F4 已创建）
- [ ] Xcode License 解决后改用 git submodule 管理 HAL 库
- [ ] F2/F3 SPI 预分频器 APB 时钟值校准（F2=60MHz，F3=36MHz，当前沿用 F4 的 84MHz）
- [ ] H7 ADC 验证（部分 H7 为 16-bit ADC，当前按 12-bit 实现）
