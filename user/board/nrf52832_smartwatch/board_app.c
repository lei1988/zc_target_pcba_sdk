/**
 * @file    board_app.c
 * @brief   智能手表 PCBA 测试组件组装入口
 */
#include "board.h"

#include "zc_battery_comp.h"
#include "zc_button_comp.h"
#include "zc_display_comp.h"
#include "zc_haptic_comp.h"
#include "zc_imu_comp.h"
#include "zc_ppg_comp.h"

void board_app_init(void)
{
#ifdef ZC_PPG_COMP_EN
    {
        zc_ppg_cfg_t c = {0};
        zc_ppg_init(&c);
    }
#endif

#ifdef ZC_IMU_COMP_EN
    {
        zc_imu_cfg_t c = {0};
        zc_imu_init(&c);
    }
#endif

#ifdef ZC_BATTERY_COMP_EN
    {
        zc_battery_cfg_t c = {0};
        zc_battery_init(&c);
    }
#endif

#ifdef ZC_HAPTIC_COMP_EN
    {
        zc_haptic_cfg_t c = {0};
        c.pwm_timer = BOARD_HAPTIC_PWM_TIM;
        c.pwm_channel = BOARD_HAPTIC_PWM_CH;
        c.pwm_freq_hz = BOARD_HAPTIC_PWM_FREQ;
        c.pwm_duty_pct = BOARD_HAPTIC_PWM_DUTY;
        c.en_pin = BOARD_HAPTIC_EN_PIN;
        c.adc_id = BOARD_HAPTIC_ADC_ID;
        c.adc_ch = BOARD_HAPTIC_ADC_CH;
        c.min_ma = BOARD_HAPTIC_MIN_MA;
        c.max_ma = BOARD_HAPTIC_MAX_MA;
        zc_haptic_init(&c);
    }
#endif

#ifdef ZC_BUTTON_COMP_EN
    {
        zc_button_cfg_t c = {0};
        zc_button_init(&c);
    }
#endif

}