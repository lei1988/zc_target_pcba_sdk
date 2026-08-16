#include "zc_pwm_api.h"
#include "fsl_mrt.h"
#include "fsl_clock.h"
#include "fsl_reset.h"
#include <string.h>

#ifdef BSP_USING_PWM

#define MRT_CLK_HZ    18000000UL
#define PWM_INST_MAX  1
#define PWM_CH_MAX    4

static MRT_Type *s_mrt_base;
static uint32_t  s_period[PWM_CH_MAX];
static uint32_t  s_pulse[PWM_CH_MAX];

static void mrt_clk_enable(void)
{
    CLOCK_EnableClock(kCLOCK_Mrt);
}

int zc_pwm_init(const zc_pwm_cfg_t *cfg)
{
    if (!cfg || cfg->timer_id != 1) return -1;
    if (cfg->channel < 1 || cfg->channel > PWM_CH_MAX) return -1;

    mrt_clk_enable();
    s_mrt_base = MRT0;

    mrt_config_t mrt_cfg;
    MRT_GetDefaultConfig(&mrt_cfg);
    MRT_Init(s_mrt_base, &mrt_cfg);

    uint32_t period = MRT_CLK_HZ / cfg->freq_hz;
    uint32_t pulse  = period * cfg->duty_pct / 100;

    uint8_t ch = cfg->channel - 1;
    s_period[ch] = period;
    s_pulse[ch]  = pulse;

    MRT_SetupChannelMode(s_mrt_base, (mrt_chnl_t)ch, kMRT_RepeatMode);
    MRT_StartTimer(s_mrt_base, (mrt_chnl_t)ch, period);

    return 0;
}

int zc_pwm_start(uint8_t timer_id, uint8_t channel)
{
    if (timer_id != 1 || channel < 1 || channel > PWM_CH_MAX) return -1;
    uint8_t ch = channel - 1;
    MRT_StartTimer(s_mrt_base, (mrt_chnl_t)ch, s_period[ch]);
    return 0;
}

int zc_pwm_stop(uint8_t timer_id, uint8_t channel)
{
    if (timer_id != 1 || channel < 1 || channel > PWM_CH_MAX) return -1;
    uint8_t ch = channel - 1;
    MRT_StopTimer(s_mrt_base, (mrt_chnl_t)ch);
    return 0;
}

int zc_pwm_set_duty(uint8_t timer_id, uint8_t channel, uint8_t duty_pct)
{
    if (timer_id != 1 || channel < 1 || channel > PWM_CH_MAX) return -1;
    uint8_t ch = channel - 1;
    s_pulse[ch] = s_period[ch] * duty_pct / 100;
    return 0;
}

int zc_pwm_set_freq(uint8_t timer_id, uint8_t channel, uint32_t freq_hz)
{
    if (timer_id != 1 || channel < 1 || channel > PWM_CH_MAX) return -1;
    uint8_t ch = channel - 1;
    s_period[ch] = MRT_CLK_HZ / freq_hz;
    MRT_StopTimer(s_mrt_base, (mrt_chnl_t)ch);
    MRT_StartTimer(s_mrt_base, (mrt_chnl_t)ch, s_period[ch]);
    return 0;
}

int zc_pwm_deinit(uint8_t timer_id, uint8_t channel)
{
    if (timer_id != 1 || channel < 1 || channel > PWM_CH_MAX) return -1;
    zc_pwm_stop(timer_id, channel);
    return 0;
}

#endif /* BSP_USING_PWM */
