/**
 * @file    board_app.c
 * @brief   加湿器 PCBA 测试组件组装入口
 */
#include "board.h"

#include "zc_button_comp.h"
#include "zc_fan_motor_comp.h"
#include "zc_gpio_comp.h"
#include "zc_led_comp.h"
#include "zc_pwm_comp.h"
#include "zc_temp_comp.h"

void board_app_init(void)
{
#ifdef ZC_FAN_MOTOR_COMP_EN
    {
        zc_fan_motor_cfg_t c = {0};
        c.pwm_timer = BOARD_FAN_MOTOR_PWM_TIM;
        c.pwm_channel = BOARD_FAN_MOTOR_PWM_CH;
        c.pwm_freq_hz = BOARD_FAN_MOTOR_PWM_FREQ;
        c.pwm_duty_pct = BOARD_FAN_MOTOR_PWM_DUTY;
        c.en_pin = BOARD_FAN_MOTOR_EN_PIN;
        c.adc_id = BOARD_FAN_MOTOR_ADC_ID;
        c.adc_ch = BOARD_FAN_MOTOR_ADC_CH;
        c.min_ma = BOARD_FAN_MOTOR_MIN_MA;
        c.max_ma = BOARD_FAN_MOTOR_MAX_MA;
        zc_fan_motor_init(&c);
    }
#endif

#ifdef ZC_TEMP_COMP_EN
    {
        zc_temp_cfg_t c = {0};
        zc_temp_init(&c);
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