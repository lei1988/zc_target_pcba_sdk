/**
 * @file    board_config.h
 * @brief   烟雾探测器 PCBA 外设引脚配置表（真值来源）
 *
 * 处理器：PSoC4（Infineon，Cortex-M0+）
 * 引脚号为占位示例，正式项目需替换为真实硬件资料。
 */
#ifndef __BOARD_CONFIG_H
#define __BOARD_CONFIG_H

/* ===== 烟感（zc_adc_comp，C 类）===== */
#define BOARD_ADC_ID      (1)
#define BOARD_ADC_TIMEOUT (100)

/* ===== 蜂鸣器（zc_buzzer_comp，B 类）===== */
#define BOARD_BUZZER_PWM_TIM    (1)
#define BOARD_BUZZER_PWM_CH     (1)
#define BOARD_BUZZER_PWM_FREQ   (1000)
#define BOARD_BUZZER_PWM_DUTY   (50)
#define BOARD_BUZZER_EN_PIN     ZC_PA0
#define BOARD_BUZZER_ADC_ID     (1)
#define BOARD_BUZZER_ADC_CH     (1)
#define BOARD_BUZZER_MIN_MA     (10)
#define BOARD_BUZZER_MAX_MA     (500)
#define BOARD_BUZZER_DRIVE_MS   (100)

/* ===== 电池（zc_battery_comp，A 类）===== */
#define BOARD_BATTERY_SAMPLE_COUNT (8)
#define BOARD_BATTERY_MIN_VALUE   (0)
#define BOARD_BATTERY_MAX_VALUE   (3300)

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

/* ===== 测试按键（zc_button_comp，A 类）===== */
#define BOARD_BUTTON_SAMPLE_COUNT (8)
#define BOARD_BUTTON_MIN_VALUE   (0)
#define BOARD_BUTTON_MAX_VALUE   (3300)

#endif /* __BOARD_CONFIG_H */
