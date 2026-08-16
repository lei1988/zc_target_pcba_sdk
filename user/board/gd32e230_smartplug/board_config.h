/**
 * @file    board_config.h
 * @brief   智能插座 PCBA 外设引脚配置表（真值来源）
 *
 * 处理器：GD32E230（GigaDevice，Cortex-M23）
 * 引脚号为占位示例，正式项目需替换为真实硬件资料。
 */
#ifndef __BOARD_CONFIG_H
#define __BOARD_CONFIG_H

/* ===== 继电器（zc_gpio_comp，C 类）===== */
#define BOARD_GPIO_ID      (1)
#define BOARD_GPIO_TIMEOUT (100)

/* ===== 电能计量（zc_meter_comp，A 类）===== */
#define BOARD_METER_SAMPLE_COUNT (8)
#define BOARD_METER_MIN_VALUE   (0)
#define BOARD_METER_MAX_VALUE   (3300)

/* ===== 温湿度（zc_temp_comp，A 类）===== */
#define BOARD_TEMP_SAMPLE_COUNT (8)
#define BOARD_TEMP_MIN_VALUE   (0)
#define BOARD_TEMP_MAX_VALUE   (3300)

/* ===== 按键（zc_button_comp，A 类）===== */
#define BOARD_BUTTON_SAMPLE_COUNT (8)
#define BOARD_BUTTON_MIN_VALUE   (0)
#define BOARD_BUTTON_MAX_VALUE   (3300)

#endif /* __BOARD_CONFIG_H */
