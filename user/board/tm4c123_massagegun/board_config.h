/**
 * @file    board_config.h
 * @brief   筋膜枪 PCBA 外设引脚配置表（真值来源）
 *
 * 处理器：TM4C123Gx（TI，Cortex-M4F）
 * 引脚号为占位示例，正式项目需替换为真实硬件资料。
 */
#ifndef __BOARD_CONFIG_H
#define __BOARD_CONFIG_H

/* ===== 无刷电机（zc_bh_motor_comp，B 类）===== */
#define BOARD_BH_MOTOR_PWM_TIM    (1)
#define BOARD_BH_MOTOR_PWM_CH     (1)
#define BOARD_BH_MOTOR_PWM_FREQ   (1000)
#define BOARD_BH_MOTOR_PWM_DUTY   (50)
#define BOARD_BH_MOTOR_EN_PIN     ZC_PA0
#define BOARD_BH_MOTOR_ADC_ID     (1)
#define BOARD_BH_MOTOR_ADC_CH     (1)
#define BOARD_BH_MOTOR_MIN_MA     (10)
#define BOARD_BH_MOTOR_MAX_MA     (500)
#define BOARD_BH_MOTOR_DRIVE_MS   (100)

/* ===== 电池（zc_battery_comp，A 类）===== */
#define BOARD_BATTERY_SAMPLE_COUNT (8)
#define BOARD_BATTERY_MIN_VALUE   (0)
#define BOARD_BATTERY_MAX_VALUE   (3300)

/* ===== 按键（zc_button_comp，A 类）===== */
#define BOARD_BUTTON_SAMPLE_COUNT (8)
#define BOARD_BUTTON_MIN_VALUE   (0)
#define BOARD_BUTTON_MAX_VALUE   (3300)

/* ===== LED（zc_led_comp，B 类）===== */
#define BOARD_LED_PWM_TIM    (1)
#define BOARD_LED_PWM_CH     (1)
#define BOARD_LED_PWM_FREQ   (1000)
#define BOARD_LED_PWM_DUTY   (50)
#define BOARD_LED_EN_PIN     ZC_PA0
#define BOARD_LED_ADC_ID     (1)
#define BOARD_LED_ADC_CH     (1)
#define BOARD_LED_MIN_MA     (10)
#define BOARD_LED_MAX_MA     (500)
#define BOARD_LED_DRIVE_MS   (100)

#endif /* __BOARD_CONFIG_H */
