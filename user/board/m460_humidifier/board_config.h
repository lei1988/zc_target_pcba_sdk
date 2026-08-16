/**
 * @file    board_config.h
 * @brief   加湿器 PCBA 外设引脚配置表（真值来源）
 *
 * 处理器：M460ACAE（Nuvoton，Cortex-M4）
 * 引脚号为占位示例，正式项目需替换为真实硬件资料。
 */
#ifndef __BOARD_CONFIG_H
#define __BOARD_CONFIG_H

/* ===== 雾化片（zc_pwm_comp，C 类）===== */
#define BOARD_PWM_ID      (1)
#define BOARD_PWM_TIMEOUT (100)

/* ===== 风扇（zc_fan_motor_comp，B 类）===== */
#define BOARD_FAN_MOTOR_PWM_TIM    (1)
#define BOARD_FAN_MOTOR_PWM_CH     (1)
#define BOARD_FAN_MOTOR_PWM_FREQ   (1000)
#define BOARD_FAN_MOTOR_PWM_DUTY   (50)
#define BOARD_FAN_MOTOR_EN_PIN     ZC_PA0
#define BOARD_FAN_MOTOR_ADC_ID     (1)
#define BOARD_FAN_MOTOR_ADC_CH     (1)
#define BOARD_FAN_MOTOR_MIN_MA     (10)
#define BOARD_FAN_MOTOR_MAX_MA     (500)
#define BOARD_FAN_MOTOR_DRIVE_MS   (100)

/* ===== 水位（zc_gpio_comp，C 类）===== */
#define BOARD_GPIO_ID      (1)
#define BOARD_GPIO_TIMEOUT (100)

/* ===== 温湿度（zc_temp_comp，A 类）===== */
#define BOARD_TEMP_SAMPLE_COUNT (8)
#define BOARD_TEMP_MIN_VALUE   (0)
#define BOARD_TEMP_MAX_VALUE   (3300)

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

/* ===== 按键（zc_button_comp，A 类）===== */
#define BOARD_BUTTON_SAMPLE_COUNT (8)
#define BOARD_BUTTON_MIN_VALUE   (0)
#define BOARD_BUTTON_MAX_VALUE   (3300)

#endif /* __BOARD_CONFIG_H */
