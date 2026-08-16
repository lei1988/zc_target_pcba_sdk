/**
 * @file    board_config.h
 * @brief   空气炸锅 PCBA 外设引脚配置表（真值来源）
 *
 * 处理器：STM32F103C8（Cortex-M3，72MHz，64KB Flash，20KB RAM）
 * 板上外设：加热丝、风扇电机、温度NTC、蜂鸣器、按键
 *
 * 本文件是"配置驱动适配"的落点：引脚/参数/阈值全部以宏形式在此存档，
 * board_app.c 把宏填入各 mod_comp 组件的 cfg 结构。修改后可用
 * tools/gen_board_config_table.py 生成 board_config.md 存档。
 *
 * 注意：引脚号为占位示例，正式项目需替换为真实硬件资料。
 */
#ifndef __BOARD_CONFIG_H
#define __BOARD_CONFIG_H

/* ==================== 加热丝（actuator/zc_heater_comp，B 类） ==================== */
#define BOARD_HEATER_PWM_TIM        (1)        /* TIM1_CH1 */
#define BOARD_HEATER_PWM_CH         (1)
#define BOARD_HEATER_PWM_FREQ_HZ    (1000)     /* 加热占空比调制载波 */
#define BOARD_HEATER_PWM_DUTY_PCT   (50)
#define BOARD_HEATER_EN_PIN         ZC_PC13    /* 继电器/可控硅使能 */
#define BOARD_HEATER_ADC_ID         (1)
#define BOARD_HEATER_ADC_CH         (1)        /* ADC1_IN1 电流采样 */
#define BOARD_HEATER_ADC_VREF_MV    (3300)
#define BOARD_HEATER_ADC_MAX_COUNT  (4095)
#define BOARD_HEATER_ADC_SHUNT_MOHM (100)      /* 采样电阻 100 毫欧 */
#define BOARD_HEATER_MIN_MA         (100)      /* 加热回路电流下限 */
#define BOARD_HEATER_MAX_MA         (2000)     /* 加热回路电流上限 */
#define BOARD_HEATER_DRIVE_MS       (200)

/* ==================== 风扇电机（motor/zc_fan_motor_comp，B 类） ==================== */
#define BOARD_FAN_PWM_TIM           (1)
#define BOARD_FAN_PWM_CH            (2)        /* TIM1_CH2 */
#define BOARD_FAN_PWM_FREQ_HZ       (20000)
#define BOARD_FAN_PWM_DUTY_PCT      (60)
#define BOARD_FAN_EN_PIN            ZC_PC14
#define BOARD_FAN_ADC_ID            (1)
#define BOARD_FAN_ADC_CH            (2)        /* ADC1_IN2 */
#define BOARD_FAN_ADC_VREF_MV       (3300)
#define BOARD_FAN_ADC_MAX_COUNT     (4095)
#define BOARD_FAN_ADC_SHUNT_MOHM    (100)
#define BOARD_FAN_MIN_MA            (50)
#define BOARD_FAN_MAX_MA            (500)
#define BOARD_FAN_DRIVE_MS          (300)

/* ==================== 温度 NTC（sensor/zc_temp_comp，A 类，ADC 采样） ==================== */
#define BOARD_TEMP_ADC_ID           (1)
#define BOARD_TEMP_ADC_CH           (3)        /* ADC1_IN3 */
#define BOARD_TEMP_ADC_VREF_MV      (3300)
#define BOARD_TEMP_ADC_MAX_COUNT    (4095)
#define BOARD_TEMP_SAMPLE_COUNT     (16)
#define BOARD_TEMP_MIN_MV           (0)        /* NTC 分压电压下限（mV） */
#define BOARD_TEMP_MAX_MV           (3300)     /* NTC 分压电压上限（mV） */

/* ==================== 蜂鸣器（audio/zc_buzzer_comp，B 类，已实现） ==================== */
#define BOARD_BUZZER_TYPE           ZC_BUZZER_TYPE_ACTIVE
#define BOARD_BUZZER_GPIO_PIN       ZC_PB0
#define BOARD_BUZZER_ACTIVE_LEVEL   (1)
#define BOARD_BUZZER_DRIVE_MS       (100)

/* ==================== 按键（input/zc_button_comp，A 类，GPIO） ==================== */
#define BOARD_BUTTON_GPIO_PIN       ZC_PB1
#define BOARD_BUTTON_SAMPLE_COUNT   (4)
#define BOARD_BUTTON_MIN_VALUE      (0)
#define BOARD_BUTTON_MAX_VALUE      (1)

#endif /* __BOARD_CONFIG_H */
