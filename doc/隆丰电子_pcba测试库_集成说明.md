# 隆丰电子 PCBA 测试库 集成说明

**文档版本**：v1.0
**日期**：2026-08-15
**状态**：草稿（配套 `doc/stm324f429_隆丰电子_pcba测试用例.md` 的实际交付说明）

---

## 一、这份文档给谁看

本文档面向**隆丰电子的固件工程师**，说明如何把我方交付的静态库链接进你们自己的 STM32F429 工程，以及如何调用库里暴露的接口完成电机、光照传感器的测试。你不需要读我方的驱动实现源码，只需要看本文档 + 交付的头文件即可完成集成。

## 二、交付物清单

```
隆丰电子_stm32f429_测试库/
├── libzc_target_pcba_longfeng.a     # 静态库本体（GCC ABI，见第三节）
├── include/
│   ├── zc_bl_motor_comp.h           # 电机测试模块公共接口
│   └── zc_light_comp.h              # 光照传感器测试模块公共接口
└── 隆丰电子_pcba测试库_集成说明.md  # 本文档
```

只需要这两个头文件——`zc_bl_motor_comp.h`/`zc_light_comp.h` 本身只依赖 `<stdint.h>`，不引用任何芯片专属头文件，也不引用库内部使用的 `zc_pwm_api.h`/`zc_adc_api.h`/`zc_gpio_api.h`/`zc_i2c_api.h`（那些是库内部实现细节，链接时符号已经在 `.a` 里解析完毕，你们工程不需要看到它们）。

## 三、编译环境要求（必须先核对，否则可能链接失败或运行时异常）

| 项目 | 要求 |
|---|---|
| 工具链 | `arm-none-eabi-gcc`，本库编译时使用版本 10.3.1（GNU Arm Embedded Toolchain 10.3-2021.10） |
| CPU 架构 | `-mcpu=cortex-m4 -mthumb` |
| 浮点 ABI | 本库不使用浮点运算（电机算法用 Q12 定点数实现），理论上对 `-mfloat-abi` 设置不敏感，但**仍建议你们工程实际使用的 `-mfloat-abi`/`-mfpu` 设置与我方交付时登记的值一致**，避免其他链接单元之间的 ABI 不一致问题 |
| C 标准 | C99 或更高 |

**交付前核对清单**（我方与你们工程师需要各自确认一遍，双方书面记录）：
- [ ] 编译器版本号一致（或至少确认主版本号兼容）
- [ ] `-mcpu`/`-mfpu`/`-mfloat-abi` 参数一致
- [ ] 你们工程里没有跟本库冲突的同名符号（见第七节）

## 四、调用顺序（必须按顺序，否则行为未定义）

```
初始化阶段（一次性）：
  zc_bl_motor_init(&motor_cfg)     // 配置 PWM/ADC/GPIO，不使能输出
  zc_light_init(&light_cfg)        // I2C 总线探测 + 传感器上电

测试阶段（你们决定何时触发，本库不会自己决定）：
  zc_bl_motor_self_test(&selftest_cfg, &report)   // 阻塞式，内部完成使能→加速→采样→判定→安全关断全流程
  zc_light_read_lux(&lux)                          // 单次读取光照值

判定阶段：
  看 report.code 是否等于 ZC_BL_MOTOR_SELFTEST_PASS
  看 zc_light_read_lux() 的返回值是否为 0，以及 lux 数值是否在你们预期范围内
```

**为什么初始化和测试要分开两步，而不是一个函数搞定**：`zc_bl_motor_init()` 只配置硬件、不通电，方便你们工程在其他初始化逻辑跑完之后再决定何时真正触发测试（比如等治具确认已经接好夹具、确认电源电压正常之后）。这是刻意的设计，不是遗漏。

### 4.1 电机测试参数示例（`zc_bl_motor_cfg_t` 字段填写示例）

```c
zc_bl_motor_cfg_t motor_cfg = {0};
motor_cfg.pwm_timer      = 1;      /* TIM1 */
motor_cfg.ch_u           = 1;
motor_cfg.ch_v           = 2;
motor_cfg.ch_w           = 3;
motor_cfg.pwm_freq_hz    = 20000;  /* 20kHz 载波 */
motor_cfg.adc_id         = 1;      /* ADC1 */
motor_cfg.adc_ch_ia      = 10;
motor_cfg.adc_ch_ib      = 11;
motor_cfg.adc_vref_mv    = 3300;
motor_cfg.adc_max_count  = 4095;   /* STM32F429 ADC 是 12-bit，务必填对，见第六节 */
motor_cfg.en_pin         = ZC_PD10; /* 需要 #include "zc_pin_def.h"，或直接传数值 */
motor_cfg.fault_pin      = ZC_PD11;
motor_cfg.pi_kp          = 800;    /* Q12 定点，测试用初始值，需按实际电机重新标定 */
motor_cfg.pi_ki          = 40;
motor_cfg.iq_ref         = 300;

zc_bl_motor_init(&motor_cfg);
```

具体数值均是**测试用占位值**，需要你们按实际电机规格（额定电流、堵转电流、绕组电阻等）与我方一起重新标定，不能直接照抄用于产线判定。

### 4.2 电机自检参数示例（`zc_bl_motor_selftest_cfg_t`）

```c
zc_bl_motor_selftest_cfg_t selftest_cfg = {0};
selftest_cfg.startup_step_count  = 200;   /* 开环加速步数 */
selftest_cfg.settle_sample_count = 50;    /* 稳态窗口采样次数 */
selftest_cfg.min_current_ma      = 50;    /* 低于此值判定"无电流响应" */
selftest_cfg.max_current_ma      = 2000;  /* 高于此值判定"过流" */
selftest_cfg.step_delay          = my_delay_1ms;  /* 你们自己提供的延时函数，可以是 NULL */

zc_bl_motor_selftest_report_t report;
zc_bl_motor_self_test(&selftest_cfg, &report);

if (report.code == ZC_BL_MOTOR_SELFTEST_PASS) {
    /* 测试通过 */
} else {
    /* report.code 具体是哪种失败，见 zc_bl_motor_comp.h 里的枚举注释 */
}
```

`step_delay` 是一个函数指针，由你们工程提供——本库不会自己创建定时器或占用系统调度资源，每一步之间要不要延时、延时多久，完全由你们决定。传 `NULL` 表示不延时（开环步进会尽可能快地空转）。

### 4.3 光照传感器示例

```c
zc_light_cfg_t light_cfg = {0};
light_cfg.i2c_id   = 1;      /* I2C1 */
light_cfg.dev_addr = 0x23;   /* BH1750，ADDR 接 GND */

zc_light_init(&light_cfg);

uint32_t lux = 0;
if (zc_light_read_lux(&lux) == 0) {
    /* lux 是光照强度，单位 lux */
}
```

## 五、必须知道的限制（如实说明，不含糊）

1. **电机测试不是量产级调速控制器。** `zc_bl_motor_self_test()` 内部用软件循环驱动开环步进，不是硬件定时器/ADC中断同步的实时闭环控制。它能验证"电机通电后有没有电流响应、驱动器和故障引脚工作是否正常"，但达不到平滑调速的水准，也不适合用来做电机性能测试，只适合用于产线的"通/断"型自检。
2. **自检函数是阻塞式的。** `zc_bl_motor_self_test()` 调用期间会占用 CPU 直到自检流程走完（成功或失败），不会主动让出 CPU。如果你们工程跑在 RTOS 上，建议在一个独立任务里调用，避免阻塞其他关键任务。
3. **ADC 位宽必须填对。** `motor_cfg.adc_max_count` 这个字段决定了电流采样的零点计算，STM32F429 是 12-bit ADC 应填 4095，如果填错，电流读数会全部偏移，不会报错，只会悄悄给出错误的判定结果。

## 六、已知限制与跨芯片可移植性

本库的电机/传感器测试逻辑代码本身不包含任何 STM32 专属代码，理论上可以直接移植到其他已经实现了同一套底层接口（`zc_pwm_api.h`/`zc_adc_api.h`/`zc_gpio_api.h`/`zc_i2c_api.h`）的芯片平台上重新编译，不需要改测试逻辑代码。但这不是无条件成立的，具体限制记录在《PCBA测试SDK实施方案.md》里，如果隆丰电子未来有换芯片平台的计划，请提前告知，我方会核对目标芯片是否满足前提条件。

## 七、交付前检查清单（我方与客户双方确认）

- [ ] 工具链版本、`-mcpu`/`-mfpu`/`-mfloat-abi` 参数已核对一致（第三节）
- [ ] 你们工程源码中不存在与本库冲突的符号（本库不含任何中断服务函数、不含 `main()`、不含 `_write`/`_sbrk` 等系统调用符号，理论上不会跟你们工程冲突；如果链接时报重复符号，请联系我方核查）
- [ ] 电机测试参数（第4.1节）已按实际电机规格重新标定，不是测试占位值
- [ ] 电机自检判定阈值（第4.2节）已按实际电机规格重新标定
- [ ] 已确认何时触发测试的调用时机（本库不会自己决定，需要你们工程主动调用）
