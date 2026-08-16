/**
 * @file    board_app.c
 * @brief   扫地机器人 PCBA 测试组件组装入口
 */
#include "board.h"

#include "zc_battery_comp.h"
#include "zc_bh_motor_comp.h"
#include "zc_button_comp.h"
#include "zc_led_comp.h"
#include "zc_lidar_comp.h"
#include "zc_speaker_comp.h"
#include "zc_tof_comp.h"

void board_app_init(void)
{
#ifdef ZC_BH_MOTOR_COMP_EN
    {
        zc_bh_motor_cfg_t c = {0};
        c.pwm_timer = BOARD_BH_MOTOR_PWM_TIM;
        c.pwm_channel = BOARD_BH_MOTOR_PWM_CH;
        c.pwm_freq_hz = BOARD_BH_MOTOR_PWM_FREQ;
        c.pwm_duty_pct = BOARD_BH_MOTOR_PWM_DUTY;
        c.en_pin = BOARD_BH_MOTOR_EN_PIN;
        c.adc_id = BOARD_BH_MOTOR_ADC_ID;
        c.adc_ch = BOARD_BH_MOTOR_ADC_CH;
        c.min_ma = BOARD_BH_MOTOR_MIN_MA;
        c.max_ma = BOARD_BH_MOTOR_MAX_MA;
        zc_bh_motor_init(&c);
    }
#endif

#ifdef ZC_LIDAR_COMP_EN
    {
        zc_lidar_cfg_t c = {0};
        zc_lidar_init(&c);
    }
#endif

#ifdef ZC_TOF_COMP_EN
    {
        zc_tof_cfg_t c = {0};
        zc_tof_init(&c);
    }
#endif

#ifdef ZC_BATTERY_COMP_EN
    {
        zc_battery_cfg_t c = {0};
        zc_battery_init(&c);
    }
#endif

#ifdef ZC_SPEAKER_COMP_EN
    {
        zc_speaker_cfg_t c = {0};
        c.pwm_timer = BOARD_SPEAKER_PWM_TIM;
        c.pwm_channel = BOARD_SPEAKER_PWM_CH;
        c.pwm_freq_hz = BOARD_SPEAKER_PWM_FREQ;
        c.pwm_duty_pct = BOARD_SPEAKER_PWM_DUTY;
        c.en_pin = BOARD_SPEAKER_EN_PIN;
        c.adc_id = BOARD_SPEAKER_ADC_ID;
        c.adc_ch = BOARD_SPEAKER_ADC_CH;
        c.min_ma = BOARD_SPEAKER_MIN_MA;
        c.max_ma = BOARD_SPEAKER_MAX_MA;
        zc_speaker_init(&c);
    }
#endif

#ifdef ZC_BUTTON_COMP_EN
    {
        zc_button_cfg_t c = {0};
        zc_button_init(&c);
    }
#endif

#ifdef ZC_LED_COMP_EN
    {
        zc_led_cfg_t c = {0};
        c.pwm_timer = BOARD_LED_PWM_TIM;
        c.pwm_channel = BOARD_LED_PWM_CH;
        c.pwm_freq_hz = BOARD_LED_PWM_FREQ;
        c.pwm_duty_pct = BOARD_LED_PWM_DUTY;
        c.en_pin = BOARD_LED_EN_PIN;
        c.adc_id = BOARD_LED_ADC_ID;
        c.adc_ch = BOARD_LED_ADC_CH;
        c.min_ma = BOARD_LED_MIN_MA;
        c.max_ma = BOARD_LED_MAX_MA;
        zc_led_init(&c);
    }
#endif

}