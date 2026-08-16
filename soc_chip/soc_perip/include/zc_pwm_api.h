#ifndef __ZC_PWM_API_H
#define __ZC_PWM_API_H

#include <stdint.h>

typedef struct {
    uint8_t  timer_id;     /* 定时器编号（TIM1=1, TIM2=2...）*/
    uint8_t  channel;      /* 定时器通道（1~4）*/
    uint32_t freq_hz;      /* PWM 频率（Hz）*/
    uint8_t  duty_pct;     /* 占空比（0~100）*/
} zc_pwm_cfg_t;

/* 由各芯片 drv/drv_pwm.c 实现 */
int zc_pwm_init(const zc_pwm_cfg_t *cfg);
int zc_pwm_deinit(uint8_t timer_id, uint8_t channel);
int zc_pwm_start(uint8_t timer_id, uint8_t channel);
int zc_pwm_stop(uint8_t timer_id, uint8_t channel);
int zc_pwm_set_freq(uint8_t timer_id, uint8_t channel, uint32_t freq_hz);
int zc_pwm_set_duty(uint8_t timer_id, uint8_t channel, uint8_t duty_pct);

#endif /* __ZC_PWM_API_H */
