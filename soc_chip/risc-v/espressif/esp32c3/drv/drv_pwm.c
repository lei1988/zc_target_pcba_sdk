#include "esp32c3_regs.h"
#include <stdint.h>

#define LEDC_BASE DR_REG_LEDC_BASE

int zc_pwm_init(uint32_t id, uint32_t freq, uint32_t duty)
{
    (void)id;
    /* ESP32-C3 APB clock is 80MHz */
    uint32_t div = 80000000 / (freq * 1024);
    if (div < 1) div = 1;
    REG_WRITE(LEDC_BASE + LEDC_TIMER_CONF_REG, (div << 4) | (0 << 0) | (1 << 13));
    REG_WRITE(LEDC_BASE + LEDC_DUTY_REG, duty * 1023 / 100);
    REG_WRITE(LEDC_BASE + LEDC_CONF_REG, 1);
    return 0;
}

int zc_pwm_deinit(uint32_t id) { (void)id; REG_WRITE(LEDC_BASE + LEDC_CONF_REG, 0); return 0; }

int zc_pwm_start(uint32_t id) { (void)id; REG_WRITE(LEDC_BASE + LEDC_CONF_REG, 1); return 0; }

int zc_pwm_stop(uint32_t id) { (void)id; REG_WRITE(LEDC_BASE + LEDC_CONF_REG, 0); return 0; }

int zc_pwm_set_freq(uint32_t id, uint32_t freq)
{
    (void)id; (void)freq;
    return 0;
}

int zc_pwm_set_duty(uint32_t id, uint32_t duty)
{
    (void)id;
    REG_WRITE(LEDC_BASE + LEDC_DUTY_REG, duty * 1023 / 100);
    return 0;
}
