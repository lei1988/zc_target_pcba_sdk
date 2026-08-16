/**
 * @file    drv_pwm.c
 * @brief   PWM 外设驱动（GD32VF10x, RISC-V）
 *
 * 使用 GD32VF103 标准库 API 实现 zc_pwm_api.h 接口。
 * GD32VF103 支持 TIMER0 ~ TIMER6。
 */

#include "gd32vf103.h"
#include "zc_pwm_api.h"
#include <string.h>

#ifdef BSP_USING_PWM

static uint32_t const s_timer_map[] = {
    TIMER0, TIMER1, TIMER2, TIMER3, TIMER4, TIMER5, TIMER6,
};
#define TIMER_INST_MAX  (sizeof(s_timer_map) / sizeof(s_timer_map[0]))

static uint32_t const s_timer_rcu_map[] = {
    RCU_TIMER0, RCU_TIMER1, RCU_TIMER2, RCU_TIMER3,
    RCU_TIMER4, RCU_TIMER5, RCU_TIMER6,
};

int zc_pwm_init(uint8_t timer_id, uint32_t channel, uint32_t period, uint32_t pulse)
{
    if (timer_id < 1 || timer_id > TIMER_INST_MAX) return -1;
    uint32_t timer_periph = s_timer_map[timer_id - 1];
    uint32_t rcu_clock    = s_timer_rcu_map[timer_id - 1];
    rcu_periph_clock_enable(rcu_clock);
    timer_deinit(timer_periph);
    timer_disable(timer_periph);
    timer_parameter_struct timer_cfg;
    memset(&timer_cfg, 0, sizeof(timer_cfg));
    timer_cfg.prescaler         = 0U;
    timer_cfg.alignedmode       = TIMER_COUNTER_EDGE;
    timer_cfg.counterdirection  = TIMER_COUNTER_UP;
    timer_cfg.period            = period - 1U;
    timer_cfg.clockdivision     = TIMER_CKDIV_DIV1;
    timer_cfg.repetitioncounter = 0U;
    timer_init(timer_periph, &timer_cfg);
    timer_channel_output_mode_config(timer_periph, channel, TIMER_OC_MODE_PWM0);
    timer_channel_output_pulse_value_config(timer_periph, channel, pulse);
    timer_channel_output_shadow_config(timer_periph, channel, TIMER_OC_SHADOW_DISABLE);
    timer_channel_output_state_config(timer_periph, channel, TIMER_CCX_ENABLE);
    timer_enable(timer_periph);
    return 0;
}

int zc_pwm_set_duty(uint8_t timer_id, uint32_t channel, uint32_t pulse)
{
    if (timer_id < 1 || timer_id > TIMER_INST_MAX) return -1;
    timer_channel_output_pulse_value_config(s_timer_map[timer_id - 1], channel, pulse);
    return 0;
}

int zc_pwm_set_period(uint8_t timer_id, uint32_t period)
{
    if (timer_id < 1 || timer_id > TIMER_INST_MAX) return -1;
    timer_autoreload_value_config(s_timer_map[timer_id - 1], period - 1U);
    return 0;
}

int zc_pwm_start(uint8_t timer_id, uint32_t channel)
{
    if (timer_id < 1 || timer_id > TIMER_INST_MAX) return -1;
    timer_channel_output_state_config(s_timer_map[timer_id - 1], channel, TIMER_CCX_ENABLE);
    return 0;
}

int zc_pwm_stop(uint8_t timer_id, uint32_t channel)
{
    if (timer_id < 1 || timer_id > TIMER_INST_MAX) return -1;
    timer_channel_output_state_config(s_timer_map[timer_id - 1], channel, TIMER_CCX_DISABLE);
    return 0;
}

#endif /* BSP_USING_PWM */
