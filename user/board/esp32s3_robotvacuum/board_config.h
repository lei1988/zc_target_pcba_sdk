/**
 * @file    board_config.h
 * @brief   扫地机器人 PCBA 外设引脚配置表（真值来源）
 *
 * 处理器：ESP32-S3（Espressif，Xtensa）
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

/* ===== 激光雷达（zc_lidar_comp，A 类）===== */
#define BOARD_LIDAR_SAMPLE_COUNT (8)
#define BOARD_LIDAR_MIN_VALUE   (0)
#define BOARD_LIDAR_MAX_VALUE   (3300)

/* ===== ToF（zc_tof_comp，A 类）===== */
#define BOARD_TOF_SAMPLE_COUNT (8)
#define BOARD_TOF_MIN_VALUE   (0)
#define BOARD_TOF_MAX_VALUE   (3300)

/* ===== 电池（zc_battery_comp，A 类）===== */
#define BOARD_BATTERY_SAMPLE_COUNT (8)
#define BOARD_BATTERY_MIN_VALUE   (0)
#define BOARD_BATTERY_MAX_VALUE   (3300)

/* ===== 扬声器（zc_speaker_comp，B 类）===== */
#define BOARD_SPEAKER_PWM_TIM    (1)
#define BOARD_SPEAKER_PWM_CH     (1)
#define BOARD_SPEAKER_PWM_FREQ   (1000)
#define BOARD_SPEAKER_PWM_DUTY   (50)
#define BOARD_SPEAKER_EN_PIN     ZC_PA0
#define BOARD_SPEAKER_ADC_ID     (1)
#define BOARD_SPEAKER_ADC_CH     (1)
#define BOARD_SPEAKER_MIN_MA     (10)
#define BOARD_SPEAKER_MAX_MA     (500)
#define BOARD_SPEAKER_DRIVE_MS   (100)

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
