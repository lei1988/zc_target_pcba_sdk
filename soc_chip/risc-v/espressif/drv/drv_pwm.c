#include "zc_pwm_api.h"
#if defined(BSP_USING_PWM) && (defined(SOC_ESP32) || defined(SOC_ESP32S2) || defined(SOC_ESP32S3))
#include "driver/ledc.h"

int zc_pwm_init(uint32_t id, uint32_t freq, uint32_t duty)
{
    ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = freq,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ledc_timer_config(&timer);
    ledc_channel_config_t chan = {
        .gpio_num = id, .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0, .timer_sel = LEDC_TIMER_0,
        .duty = duty * 1023 / 100, .hpoint = 0,
    };
    return ledc_channel_config(&chan);
}

int zc_pwm_deinit(uint32_t id) { (void)id; return 0; }

int zc_pwm_start(uint32_t id)
{
    ledc_timer_resume(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0);
    return 0;
}

int zc_pwm_stop(uint32_t id)
{
    ledc_timer_pause(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0);
    return 0;
}

int zc_pwm_set_freq(uint32_t id, uint32_t freq)
{
    return ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, freq);
}

int zc_pwm_set_duty(uint32_t id, uint32_t duty)
{
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty * 1023 / 100);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    return 0;
}
#endif