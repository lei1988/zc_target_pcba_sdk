# 第一期：热销产品 PCBA 选型与 board 实现方案

> **版本**：v1.0　**日期**：2026-08-16
> **依据**：《doc/热销消费电子外设清单.xlsx》（27 类产品、69 种外设）+ soc_chip 现有真实驱动情况

---

## 一、选型原则

1. **卖得最好**：优先全球销量大的消费电子品类；
2. **芯片能落地**：处理器必须落在 `soc_chip` 里**已有真实驱动**的厂商（st/gigadevice/nxp/nordic/nuvoton/infineon/ti），否则 BSP 无法真实编译；
3. **外设可映射**：板上外设都能映射到 `mod_comp` 已有的 69 个组件。

## 二、第一期 8 款产品选型（每家芯片厂商各一款，验证芯片解耦）

| # | 产品（销量排名） | 处理器 | 芯片厂商 | 架构 | 芯片驱动 |
|---|---|---|---|---|---|
| 1 | 空气炸锅（小家电爆款） | STM32F103C8 | ST | Cortex-M3 | ✅ stm32f1xx |
| 2 | 智能插座/开关（智能家居） | GD32E230 | GigaDevice | Cortex-M23 | ✅ gd32e23x |
| 3 | 电动牙刷（个护） | LPC824 | NXP | Cortex-M0+ | ✅ lpc800 |
| 4 | 筋膜枪（个护） | TM4C123 | TI | Cortex-M4F | ✅ tm4c12x |
| 5 | 烟雾探测器（安防） | PSoC4 | Infineon | Cortex-M0+ | ✅ psoc4 |
| 6 | 扫地机器人（机器人） | ESP32-S3 | Espressif | Xtensa | ✅ esp32s3 |
| 7 | 智能手表/手环（穿戴） | nRF52832 | Nordic | Cortex-M4F | ✅ nrf52xx |
| 8 | 加湿器（环境电器） | M460 | Nuvoton | Cortex-M4 | ✅ m460 |

> 8 款产品覆盖 **8 家芯片厂商、5 种内核架构（M0+/M3/M4F/M23/Xtensa）**。核心目的：让"同一个 mod_comp 组件（如温度/按键/电机）在不同芯片 BSP 上不改一行代码重编译"这一『芯片解耦』原则得到真实验证——这才是第一期选型要优化的重点。

> 说明：TWS 耳机/智能音箱/安防摄像头等销量更高品类，其处理器（恒玄 BES、全志 R329、君正 T31）不在 soc_chip 现有驱动内，留第二期补 BSP。SiliconLabs 此前因纯占位（无 drv）已从 soc_chip 清理，如第一期要纳入需先补其 EFR32 驱动。


## 三、整条设计链（每个 board 都走这条链）

```
① menuconfig 选板   user/board/Kconfig：choice 选 BOARD_XXX
        ↓
② 选芯片 + 勾外设   soc_chip/Kconfig 选 STM32F103/F429；mod_comp/Kconfig 勾组件
        ↓
③ 板级配置表        board_config.h：引脚/参数/阈值宏（可生成 board_config.md 存档）
        ↓
④ BSP 适配          board.c：芯片时钟树 + GPIO 初始化（依赖芯片 HAL）
        ↓
⑤ 组装测试组件      board_app.c：把 board_config 宏填进 zc_xxx_cfg_t 并 init
        ↓
⑥ 测试工作流        board_self_test.c：汇总各组件 self_test → 良/不良 + step + 数据
        ↓
⑦ 产出静态库        scons --buildlib → libzc_target.a，客户链接 + 3 行调用
```

## 四、board 目录规划

```
user/board/
├── Kconfig / SConscript              # 板级 choice + 编译分发
├── stm32f103_airfryer/               # 空气炸锅
├── stm32f103_smartplug/              # 智能插座
├── stm32f103_toothbrush/             # 电动牙刷
├── stm32f103_massagegun/             # 筋膜枪
├── stm32f103_smokedetector/          # 烟雾探测器
├── stm32f103_humidifier/             # 加湿器
├── stm32f429_robotvacuum/            # 扫地机器人
└── stm32f103_smartwatch/             # 智能手表(简化)
```

每个 board 目录 8 个文件：`board_config.h / board.h / board.c / board_app.c / board_self_test.h / board_self_test.c / Kconfig / SConscript`。

## 五、实现顺序

1. 先实现 `stm32f103_airfryer` 作为完整示范（整条链）；
2. 复用其模板批量创建其余 7 个 board；
3. 更新 `user/board/Kconfig` / `SConscript` 与 `user/main.c` 的板级选择逻辑。

---

## 附：处理器推断依据

Excel 表未记录处理器，本方案按品类典型方案推断：小家电/个护/安防用 STM32F1/GD32E 系列 MCU；扫地机主控用 STM32F4（已有 FOC 驱动）；穿戴低功耗 BLE 用 Nordic nRF52（第二期补 BSP）。所有选型均以 `soc_chip` 内已有 `drv_*.c` + HAL 为准。
