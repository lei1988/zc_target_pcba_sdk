/**
 * @file    board_app.c
 * @brief   烟雾探测器 PCBA 测试组件组装入口
 */
#include "board.h"

#include "zc_adc_comp.h"
#include "zc_battery_comp.h"
#include "zc_button_comp.h"
#include "zc_buzzer_comp.h"
#include "zc_led_comp.h"

void board_app_init(void)
{
#ifdef ZC_BUZZER_COMP_EN
    {
        zc_buzzer_cfg_t c = {0};
        c.pwm_timer = BOARD_BUZZER_PWM_TIM;
        c.pwm_channel = BOARD_BUZZER_PWM_CH;
        c.pwm_freq_hz = BOARD_BUZZER_PWM_FREQ;
        c.pwm_duty_pct = BOARD_BUZZER_PWM_DUTY;
        c.en_pin = BOARD_BUZZER_EN_PIN;
        c.adc_id = BOARD_BUZZER_ADC_ID;
        c.adc_ch = BOARD_BUZZER_ADC_CH;
        c.min_ma = BOARD_BUZZER_MIN_MA;
        c.max_ma = BOARD_BUZZER_MAX_MA;
        zc_buzzer_init(&c);
    }
#endif

#ifdef ZC_BATTERY_COMP_EN
    {
        zc_battery_cfg_t c = {0};
        zc_battery_init(&c);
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

#ifdef ZC_BUTTON_COMP_EN
    {
        zc_button_cfg_t c = {0};
        zc_button_init(&c);
    }
#endif

}