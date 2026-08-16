#include "zc_pwm_api.h"
#include "fsl_ctimer.h"
#include "fsl_clock.h"
#include <string.h>

#ifdef BSP_USING_PWM

/* LPC55xx CTIMER 时钟频率（取决于时钟配置） */
#define CTIMER_CLK_HZ  48000000UL

#define PWM_INST_MAX  4   /* CTIMER0 ~ CTIMER4 */

static CTIMER_Type *s_ctimer_base[PWM_INST_MAX];

static CTIMER_Type * const s_tim_map[] = {
    CTIMER0, CTIMER1, CTIMER2, CTIMER3
};

static const ctimer_match_t s_ch_map[] = {
    kCTIMER_Match_0,   /* channel 1 */
    kCTIMER_Match_1,   /* channel 2 */
    kCTIMER_Match_2,   /* channel 3 */
    kCTIMER_Match_3,   /* channel 4 */
};

static void tim_clk_enable(uint8_t id)
{
    switch (id) {
    case 1: CLOCK_EnableClock(kCLOCK_Ctimer0); break;
    case 2: CLOCK_EnableClock(kCLOCK_Ctimer1); break;
    case 3: CLOCK_EnableClock(kCLOCK_Ctimer2); break;
    case 4: CLOCK_EnableClock(kCLOCK_Ctimer3); break;
    default: break;
    }
}

int zc_pwm_init(const zc_pwm_cfg_t *cfg)
{
    if (!cfg || cfg->timer_id < 1 || cfg->timer_id > PWM_INST_MAX) return -1;
    if (cfg->channel < 1 || cfg->channel > 4) return -1;

    tim_clk_enable(cfg->timer_id);

    uint8_t idx = cfg->timer_id - 1;
    s_ctimer_base[idx] = s_tim_map[idx];

    /* 计算分频和周期 */
    uint32_t period = CTIMER_CLK_HZ / cfg->freq_hz;
    uint32_t pulse  = period * cfg->duty_pct / 100;

    ctimer_config_t ct_cfg;
    CTIMER_GetDefaultConfig(&ct_cfg);

    ct_cfg.prescale = 0;
    ct_cfg.enableCounter = false;

    status_t st = CTIMER_Init(s_ctimer_base[idx], &ct_cfg);
    if (st != kStatus_Success) return -1;

    /* 设置 PWM 周期（匹配值 3 作为 PWM 周期） */
    CTIMER_SetupPwm(s_ctimer_base[idx], kCTIMER_Match_3, period,
                    s_ch_map[cfg->channel - 1], pulse, false, 0);

    return 0;
}

int zc_pwm_start(uint8_t timer_id, uint8_t channel)
{
    if (timer_id < 1 || timer_id > PWM_INST_MAX) return -1;

    CTIMER_StartTimer(s_ctimer_base[timer_id - 1]);
    return 0;
}

int zc_pwm_stop(uint8_t timer_id, uint8_t channel)
{
    if (timer_id < 1 || timer_id > PWM_INST_MAX) return -1;

    CTIMER_StopTimer(s_ctimer_base[timer_id - 1]);
    return 0;
}

int zc_pwm_set_duty(uint8_t timer_id, uint8_t channel, uint8_t duty_pct)
{
    if (timer_id < 1 || timer_id > PWM_INST_MAX || channel < 1 || channel > 4) return -1;

    uint8_t idx = timer_id - 1;
    uint32_t period = CTIMER_GetPwmPeriod(s_ctimer_base[idx], kCTIMER_Match_3);
    uint32_t pulse  = period * duty_pct / 100;

    CTIMER_UpdatePwmDutycycle(s_ctimer_base[idx], kCTIMER_Match_3,
                              s_ch_map[channel - 1], pulse);
    return 0;
}

int zc_pwm_set_freq(uint8_t timer_id, uint8_t channel, uint32_t freq_hz)
{
    if (timer_id < 1 || timer_id > PWM_INST_MAX) return -1;

    uint8_t idx = timer_id - 1;
    uint32_t period = CTIMER_CLK_HZ / freq_hz;

    /* 重新设置 PWM 周期 */
    CTIMER_SetupPwm(s_ctimer_base[idx], kCTIMER_Match_3, period,
                    s_ch_map[channel - 1], period / 2, false, 0);
    return 0;
}

int zc_pwm_deinit(uint8_t timer_id, uint8_t channel)
{
    if (timer_id < 1 || timer_id > PWM_INST_MAX) return -1;

    zc_pwm_stop(timer_id, channel);
    CTIMER_Deinit(s_ctimer_base[timer_id - 1]);
    return 0;
}

#endif /* BSP_USING_PWM */
