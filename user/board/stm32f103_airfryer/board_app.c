/**
 * @file    board_app.c
 * @brief   空气炸锅 PCBA 测试组件组装入口
 *
 * 把 board_config.h 中的引脚/参数宏转换为各 mod_comp 测试模块的配置结构体，
 * 完成初始化。board.c 只负责时钟与 GPIO 时钟，本文件负责"接线"到具体测试逻辑，
 * 保持 mod_comp/ 内部代码不感知任何板级细节。
 */
#include "board.h"

#ifdef ZC_HEATER_COMP_EN
#include "zc_heater_comp.h"
#endif
#ifdef ZC_FAN_MOTOR_COMP_EN
#include "zc_fan_motor_comp.h"
#endif
#ifdef ZC_TEMP_COMP_EN
#include "zc_temp_comp.h"
#endif
#ifdef ZC_BUZZER_COMP_EN
#include "zc_buzzer_comp.h"
#endif
#ifdef ZC_BUTTON_COMP_EN
#include "zc_button_comp.h"
#endif

void board_app_init(void)
{
#ifdef ZC_HEATER_COMP_EN
    {
        zc_heater_cfg_t c = {0};
        c.pwm_timer      = BOARD_HEATER_PWM_TIM;
        c.pwm_channel    = BOARD_HEATER_PWM_CH;
        c.pwm_freq_hz    = BOARD_HEATER_PWM_FREQ_HZ;
        c.pwm_duty_pct   = BOARD_HEATER_PWM_DUTY_PCT;
        c.en_pin         = BOARD_HEATER_EN_PIN;
        c.adc_id         = BOARD_HEATER_ADC_ID;
        c.adc_ch         = BOARD_HEATER_ADC_CH;
        c.adc_vref_mv    = BOARD_HEATER_ADC_VREF_MV;
        c.adc_max_count  = BOARD_HEATER_ADC_MAX_COUNT;
        c.adc_shunt_mohm = BOARD_HEATER_ADC_SHUNT_MOHM;
        c.min_ma         = BOARD_HEATER_MIN_MA;
        c.max_ma         = BOARD_HEATER_MAX_MA;
        zc_heater_init(&c);
    }
#endif

#ifdef ZC_FAN_MOTOR_COMP_EN
    {
        zc_fan_motor_cfg_t c = {0};
        c.pwm_timer      = BOARD_FAN_PWM_TIM;
        c.pwm_channel    = BOARD_FAN_PWM_CH;
        c.pwm_freq_hz    = BOARD_FAN_PWM_FREQ_HZ;
        c.pwm_duty_pct   = BOARD_FAN_PWM_DUTY_PCT;
        c.en_pin         = BOARD_FAN_EN_PIN;
        c.adc_id         = BOARD_FAN_ADC_ID;
        c.adc_ch         = BOARD_FAN_ADC_CH;
        c.adc_vref_mv    = BOARD_FAN_ADC_VREF_MV;
        c.adc_max_count  = BOARD_FAN_ADC_MAX_COUNT;
        c.adc_shunt_mohm = BOARD_FAN_ADC_SHUNT_MOHM;
        c.min_ma         = BOARD_FAN_MIN_MA;
        c.max_ma         = BOARD_FAN_MAX_MA;
        zc_fan_motor_init(&c);
    }
#endif

#ifdef ZC_TEMP_COMP_EN
    {
        zc_temp_cfg_t c = {0};
        c.adc_id        = BOARD_TEMP_ADC_ID;
        c.adc_ch        = BOARD_TEMP_ADC_CH;
        c.adc_vref_mv   = BOARD_TEMP_ADC_VREF_MV;
        c.adc_max_count = BOARD_TEMP_ADC_MAX_COUNT;
        zc_temp_init(&c);
    }
#endif

#ifdef ZC_BUZZER_COMP_EN
    {
        zc_buzzer_cfg_t c = {0};
        c.type         = BOARD_BUZZER_TYPE;
        c.gpio_pin     = BOARD_BUZZER_GPIO_PIN;
        c.active_level = BOARD_BUZZER_ACTIVE_LEVEL;
        zc_buzzer_init(&c);
    }
#endif

#ifdef ZC_BUTTON_COMP_EN
    {
        zc_button_cfg_t c = {0};
        c.gpio_pin = BOARD_BUTTON_GPIO_PIN;
        zc_button_init(&c);
    }
#endif
}
