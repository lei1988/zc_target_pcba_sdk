# 第二期：6 家芯片 BSP 补全任务清单

> **版本**：v1.0　**日期**：2026-08-16
> **背景**：第一期 8 家 board 目录已就绪，8 家逐个编译后，STM32F103、GD32E230 已成功产出静态库；其余 6 家经真实编译与逐文件盘点，确认卡在「芯片 BSP 不完整」。本文档是第二期专项的工作清单。

---

## 一、6 家芯片 BSP 完整性盘点（真实编译 + 逐文件核实）

| 芯片 | startup(gcc) | system | 设备头 | drv | linker | 结论 |
|---|---|---|---|---|---|---|
| TI TM4C123 | ✅ startup_gcc_TM4C123.c | ✅ | ✅ tm4c123gh6pm.h | 6 个，缺 **drv_timer** | ✅ | 基本完整 |
| Infineon PSoC4 | ✅ startup_psoc4100s.c | ✅ system_psoc4.c | ✅ cy8c4xxx.h | 6 个，缺 **drv_timer** | ✅ | 基本完整 |
| Nuvoton M460 | ✅ startup_m460.S | ✅ system_m460.c | ✅ M460.h | 6 个，缺 **drv_timer** | ✅ | 基本完整 |
| Nordic nRF52832 | ✅ gcc_startup_nrf52.S | ✅ system_nrf52.c | ❌ **nrf52832.h** | 6 个，缺 drv_timer | ✅ | 缺设备头 |
| NXP LPC824 | ❌ 只有 LPC865 的 | ❌ 只有 LPC865 的 | ❌ **fsl_device_registers.h / LPC824.h** | 6 个 | ✅ | 缺整个设备层 |
| Espressif ESP32-S3 | esp-idf 体系 | esp-idf | esp-idf | ✅ | esp-idf | 编译体系不同 |

## 二、每家芯片的 BSP 补全任务

### 任务 1：TI TM4C123 —— 补 drv_timer.c
- **缺**：`drv_timer.c`（`zc_delay_ms/us`），导致 B 类组件（电机等需延时）编译失败。
- **补法**：新建 `soc_chip/arm/ti/tm4c12x/drv/drv_timer.c`，`zc_delay_ms` 基于 SysTick（`SysCtlClockGet()` + SysTick 计数），`zc_timer_*` 用通用定时器（TivaWare 无独立基本定时器，可用 SysTick 周期回调）。
- **风险**：TI 的 `drv_pwm.c` 等 6 个 drv 可能也是从别家复制未适配，编译时会暴露，需逐个修（同 STM32F1 的经验）。

### 任务 2：Infineon PSoC4 —— 补 drv_timer.c
- **缺**：`drv_timer.c`。
- **补法**：新建 `soc_chip/arm/infineon/psoc4/drv/drv_timer.c`，`zc_delay_us` 基于 `CyDelayCycles()`（PSoC4 的周期延时 API），`zc_delay_ms` 基于 `CyDelay()`。
- **风险**：6 个 drv 需逐个编译验证适配。

### 任务 3：Nuvoton M460 —— 补 drv_timer.c
- **缺**：`drv_timer.c`。
- **补法**：新建 `soc_chip/arm/nuvoton/m460/drv/drv_timer.c`，`zc_delay_us` 基于 `CLK_SysTickDelay()`。
- **风险**：6 个 drv 需逐个编译验证适配。

### 任务 4：Nordic nRF52832 —— 补 nrf52832.h + drv_timer.c
- **缺**：`nrf52832.h`（设备头，寄存器定义，无法手写）+ `drv_timer.c`。
- **补法**：从 **Nordic nRF5 SDK**（`components/toolchain/cmsis/include/nrf52832.h`）复制 `nrf52832.h` 及配套 `nrf52832_bitfields.h` 等；`drv_timer.c` 基于 `nrf_delay_ms()`。
- **已修**：`SConscript` 的 `system_nrf52832.c → system_nrf52.c` 映射错误已修正。

### 任务 5：NXP LPC824 —— 补整套设备层
- **缺**：`fsl_device_registers.h`、`LPC824.h`、`system_LPC824.c`、`startup_LPC824.S`（当前只有 LPC865 的）。
- **补法**：从 **NXP MCUXpresso SDK**（LPC824 的 `devices/LPC824/` 目录）复制整套设备层；同时修 `SConscript` 里硬编码的 LPC865 型号映射。

### 任务 6：Espressif ESP32-S3 —— 编译体系对接
- **缺**：esp-idf 编译体系（Xtensa 工具链 + CMake/esp-idf 组件），与当前 SCons + arm-none-eabi 体系不同。
- **补法**：单独评估——要么用 esp-idf 原生构建（`idf.py`），要么把 ESP32-S3 的 drv 抽出来接入 SCons（需 Xtensa 工具链 `xtensa-esp32s3-elf-gcc`）。建议第一期暂缓，独立成任务。

## 三、drv_timer.c 统一补全模板

`zc_timer_api.h` 契约只需两个能力：阻塞延时（`zc_delay_ms/us`）+ 周期定时器（`zc_timer_init/start/stop`）。最小补全只需延时：

```c
/* 各家芯片只需实现这两个延时，周期定时器可后补 */
void zc_delay_ms(uint32_t ms);   /* 各家延时 API 封装 */
void zc_delay_us(uint32_t us);
```

| 芯片 | zc_delay_ms 底层 | zc_delay_us 底层 |
|---|---|---|
| TI TM4C123 | SysTick 计数 | SysCtlDelay 换算 |
| Infineon PSoC4 | CyDelay(ms) | CyDelayCycles(us × cyc/μs) |
| Nuvoton M460 | CLK_SysTickDelay(ms×1000) | CLK_SysTickDelay(us) |
| Nordic nRF52 | nrf_delay_ms(ms) | nrf_delay_us(us) |

## 四、优先级

1. **P0**：TI TM4C123、Infineon PSoC4、Nuvoton M460（只缺 drv_timer，可立即补全编译）；
2. **P1**：Nordic nRF52832（缺设备头，需 Nordic SDK）；
3. **P2**：NXP LPC824（缺整套设备层，需 NXP SDK）；
4. **P3**：ESP32-S3（编译体系不同，独立评估）。

## 五、结论

真实编译证明：**"多芯片适配"里真正卡住的是芯片 BSP 的设备层/启动文件，而非上层 `mod_comp` 逻辑**——`board_config.h/board_app.c/board_self_test.c` 三家芯片完全复用，换芯片只改 `board.h`（HAL include）+ `board.c`（时钟）+ 芯片 `drv`（含 drv_timer）。补齐 P0 的 3 家后，第一期 8 家将有 5 家（STM32F103、GD32E230、TM4C123、PSoC4、M460）真正可编译。


---

## 实际编译结果（第一期 8 家芯片逐个编译）

### ✅ 编译成功（8 家全部，产出静态库）

| 芯片 | 产品 | 静态库 | 本次修复的 BSP/drv 问题 |
|---|---|---|---|
| STM32F103 | 空气炸锅 | libzc_target_pcba_airfryer.a | drv_timer 用 TIM2/3、drv_pwm 只留 TIM1~4、drv_adc 只留 ADC1/2、drv_gpio 只留 PA~E、drv_uart 只留 USART1~3（F4→F1 适配） |
| GD32E230 | 智能插座 | libzc_target_pcba_smartplug.a | 补 gd32e23x_libopt.h |
| TM4C123 | 筋膜枪 | libzc_target_pcba_massagegun.a | 补 drv_timer（SysCtlDelay）+ 厂商级 SConscript + 设备宏 TM4C123Gx |
| M460 | 加湿器 | libzc_target_pcba_humidifier.a | 补 drv_timer（CLK_SysTickDelay）+ 厂商级 SConscript + drv_adc 重写为 EADC + drv_pwm 重写为 BPWM + drv_gpio/uart 适配 M460 |
| Nordic nRF52832 | 智能手表 | libzc_target_pcba_smartwatch.a | 克隆 nrfx 仓库补 haly 层（26 个 nrfy_*.h）+ helpers + nrfx_glue.h 全部宏 + nrfx_soc_defines.h + 目录软链接 + __STATIC_INLINE/IRQn_Type/UART 关闭 |
| Infineon PSoC4 | 烟雾探测器 | libzc_target_pcba_smokedetector.a | 克隆 mtb-pdl-cat2 补 ip/ 外设寄存器头（82 个 cyip_*.h）+ 完整 psoc4100s_config.h + 寄存器宏（CY_REG32_CLR_SET 等）+ 换有 SAR 的 cy8c4125lqa_s433 + drv_pwm 适配新版 TCPWM + drv_gpio 删 GPIO_PRT5 |
| NXP LPC824 | 电动牙刷 | libzc_target_pcba_toothbrush.a | 补 fsl_device_registers.h/LPC824.h/LPC824_features.h/system_LPC824 + 换 LPC824 专属 fsl_clock/fsl_adc/fsl_power/fsl_reset + drv_adc 重写为 ConvSeqA + drv_gpio 删 GPIO1/IOCON_FUNC0 |
| Espressif ESP32-S3 | 扫地机器人 | libzc_target_pcba_robotvacuum.a | 下载 xtensa-esp-elf 工具链（160MB，8 线程分段下载）+ zc_config.py 新增 xtensa 平台分支（SOC_ESP32S3→esp32s3/xtensa、DEVICE 置空）+ board.h 改裸寄存器检查 + drv 层全部重写适配契约接口（adc/pwm/uart/i2c/spi 从旧版 uint32 签名改为 zc_*_cfg_t） |

### 芯片解耦验证结论

用 **8 家真实芯片**（Cortex-M0+/M3/M4/M4F/M23 + Nordic nRF52 + PSoC4 + LPC824 + Xtensa ESP32-S3）编译，验证了架构核心假设：

1. **上层 `mod_comp`/`board_config.h`/`board_app.c`/`board_self_test.c` 完全芯片无关**——8 家 board 这 4 个文件结构一致，换芯片零改动。
2. **契约层 `zc_*_api.h` 芯片无关成立**——8 家芯片共用同一套契约，组件代码未改一行。
3. **芯片 BSP 层是主要工作量**——每家芯片的 `drv_*.c` 都有"从别的芯片复制未适配"的 bug（STM32F1 的 F4→F1、M460 的 ADC/PWM→EADC/BPWM、PSoC4 的 SAR/实例宏、LPC824 的 LPC86x→LPC82x 驱动、ESP32-S3 的旧版签名），必须逐个真实编译才能暴露。
4. **架构上 ARM 与 Xtensa 双架构通吃**——`zc_config.py` 的 `SOC_FAMILY_CPU_ARCH` 兜底表 + `DEVICE` 参数按 ARCH 分支，即可在同一套 SCons 构建下覆盖 ARM Cortex-M 与 Xtensa LX7 两种指令集，无需改上层。

### 备注

- ESP32-S3 工具链 `xtensa-esp-elf-16.1.0_20260609-aarch64-apple-darwin.tar.gz`（160MB）已下载解压到 `/tmp/xtensa_extract/xtensa-esp-elf`，`.config` 里 `TOOLCHAIN_GCC_PATH` 指向该路径；正式使用建议移到 `/opt/` 下（当前 /opt 需要 sudo，未移动，路径临时放在 /tmp）。
- 多芯片批量出包时注意：`LIBRARY_NAME` 是全局配置，切换 board 必须同步更新，否则新编译会覆盖上一个 board 的 `.a` 产物。



