#include "zc_pwm_api.h"
#include "m460.h"
#include "bpwm.h"
#include <string.h>

#ifdef BSP_USING_PWM

/* M460 有 BPWM0/BPWM1 两组基本 PWM，每组 6 通道 */
#define PWM_GROUP_MAX  2

static BPWM_T * const s_pwm_map[] = { BPWM0, BPWM1 };

static void pwm_clk_enable(uint8_t timer_id)
{
    switch (timer_id)
    {
    case 1: CLK_EnableModuleClock(BPWM0_MODULE); break;
    case 2: CLK_EnableModuleClock(BPWM1_MODULE); break;
    default: break;
    }
}

int zc_pwm_init(const zc_pwm_cfg_t *cfg)
{
    if (!cfg || cfg->timer_id < 1 || cfg->timer_id > PWM_GROUP_MAX) return -1;
    if (cfg->channel < 1 || cfg->channel > 6) return -1;

    pwm_clk_enable(cfg->timer_id);

    BPWM_ConfigOutputChannel(s_pwm_map[cfg->timer_id - 1],
                             cfg->channel, cfg->freq_hz, cfg->duty_pct);
    return 0;
}

int zc_pwm_deinit(uint8_t timer_id, uint8_t channel)
{
    if (timer_id < 1 || timer_id > PWM_GROUP_MAX) return -1;
    BPWM_Stop(s_pwm_map[timer_id - 1], 1u << (channel - 1));
    return 0;
}

int zc_pwm_start(uint8_t timer_id, uint8_t channel)
{
    if (timer_id < 1 || timer_id > PWM_GROUP_MAX) return -1;
    BPWM_EnableOutput(s_pwm_map[timer_id - 1], 1u << (channel - 1));
    BPWM_Start(s_pwm_map[timer_id - 1], 1u << (channel - 1));
    return 0;
}

int zc_pwm_stop(uint8_t timer_id, uint8_t channel)
{
    if (timer_id < 1 || timer_id > PWM_GROUP_MAX) return -1;
    BPWM_Stop(s_pwm_map[timer_id - 1], 1u << (channel - 1));
    return 0;
}

int zc_pwm_set_freq(uint8_t timer_id, uint8_t channel, uint32_t freq_hz)
{
    if (timer_id < 1 || timer_id > PWM_GROUP_MAX) return -1;
    BPWM_ConfigOutputChannel(s_pwm_map[timer_id - 1], channel, freq_hz, 50);
    return 0;
}

int zc_pwm_set_duty(uint8_t timer_id, uint8_t channel, uint8_t duty_pct)
{
    uint32_t period, cmr;

    if (timer_id < 1 || timer_id > PWM_GROUP_MAX) return -1;

    period = BPWM_GET_CNR(s_pwm_map[timer_id - 1], channel);
    cmr = (period * duty_pct) / 100;
    BPWM_SET_CMR(s_pwm_map[timer_id - 1], channel, cmr);
    return 0;
}

#endif /* BSP_USING_PWM */

