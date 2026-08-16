/**
 * @file    board_config.h
 * @brief   智能手表 PCBA 外设引脚配置表（真值来源）
 *
 * 处理器：nRF52832（Nordic，Cortex-M4F）
 * 引脚号为占位示例，正式项目需替换为真实硬件资料。
 */
#ifndef __BOARD_CONFIG_H
#define __BOARD_CONFIG_H

/* ===== OLED（zc_display_comp，C 类）===== */
#define BOARD_DISPLAY_ID      (1)
#define BOARD_DISPLAY_TIMEOUT (100)

/* ===== 心率血氧（zc_ppg_comp，A 类）===== */
#define BOARD_PPG_SAMPLE_COUNT (8)
#define BOARD_PPG_MIN_VALUE   (0)
#define BOARD_PPG_MAX_VALUE   (3300)

/* ===== IMU（zc_imu_comp，A 类）===== */
#define BOARD_IMU_SAMPLE_COUNT (8)
#define BOARD_IMU_MIN_VALUE   (0)
#define BOARD_IMU_MAX_VALUE   (3300)

/* ===== 电池（zc_battery_comp，A 类）===== */
#define BOARD_BATTERY_SAMPLE_COUNT (8)
#define BOARD_BATTERY_MIN_VALUE   (0)
#define BOARD_BATTERY_MAX_VALUE   (3300)

/* ===== 振动马达（zc_haptic_comp，B 类）===== */
#define BOARD_HAPTIC_PWM_TIM    (1)
#define BOARD_HAPTIC_PWM_CH     (1)
#define BOARD_HAPTIC_PWM_FREQ   (1000)
#define BOARD_HAPTIC_PWM_DUTY   (50)
#define BOARD_HAPTIC_EN_PIN     ZC_PA0
#define BOARD_HAPTIC_ADC_ID     (1)
#define BOARD_HAPTIC_ADC_CH     (1)
#define BOARD_HAPTIC_MIN_MA     (10)
#define BOARD_HAPTIC_MAX_MA     (500)
#define BOARD_HAPTIC_DRIVE_MS   (100)

/* ===== 按键（zc_button_comp，A 类）===== */
#define BOARD_BUTTON_SAMPLE_COUNT (8)
#define BOARD_BUTTON_MIN_VALUE   (0)
#define BOARD_BUTTON_MAX_VALUE   (3300)

#endif /* __BOARD_CONFIG_H */
