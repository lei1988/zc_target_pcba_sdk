/**
 * @file    drv_pwm.c
 * @brief   PWM 外设驱动（PSoC4）
 *
 * @author  zc_team
 * @date    2026-07-19
 * @version v1.0
 *
 * 使用 Infineon PSoC4 PDL API 实现 zc_pwm_api.h 接口。
 * PSoC4 通过 TCPWM（Timer/Counter/PWM）模块实现 PWM 输出。
 * 每个 TCPWM 实例包含最多 4 个 counter，每个 counter 有独立的 PWM 通道。
 */

#include "cy_pdl.h"
#include "cy_device.h"
#include "zc_pwm_api.h"
#include <string.h>

#ifdef BSP_USING_PWM

/*======================== 私有常量 ================================*/

/** @brief TCPWM 实例数量 */
#define TCPWM_INST_MAX  1

/** @brief 每个 TCPWM 的 Counter（通道）数量 */
#define TCPWM_CNT_PER_INST  4U

/** @brief TCPWM 基址 */

/** @brief TCPWM 时钟频率（Hz），由 IMO 分频得到 */
#ifndef TCPWM_CLOCK_HZ
  #define TCPWM_CLOCK_HZ  48000000UL
#endif

/*======================== 私有变量 ================================*/

/** @brief 占空比存储（百分比，0~100）*/
static uint8_t s_duty_pct[TCPWM_INST_MAX][TCPWM_CNT_PER_INST];

/*======================== 接口实现 ================================*/

/**
 * @brief   初始化 PWM 通道
 *
 * @param   cfg   PWM 配置（timer_id=TCPWM 编号，channel=Counter 编号 1~4）
 * @return  0=成功，-1=失败
 */
int zc_pwm_init(const zc_pwm_cfg_t *cfg)
{
    if ((cfg == NULL) ||
        (cfg->timer_id < 1) || (cfg->timer_id > TCPWM_INST_MAX) ||
        (cfg->channel < 1)  || (cfg->channel > TCPWM_CNT_PER_INST)) {
        return -1;
    }

    uint32_t cnt_num = (uint32_t)(cfg->channel - 1);
    cy_stc_tcpwm_pwm_config_t pwm_cfg;

    memset(&pwm_cfg, 0, sizeof(pwm_cfg));

    /* 计算 period 值：period = clock_hz / freq */
    uint32_t period = TCPWM_CLOCK_HZ / cfg->freq_hz;
    if (period == 0U) {
        return -1;
    }

    /* 计算 compare 值（占空比）*/
    uint32_t compare = (period * (uint32_t)cfg->duty_pct) / 100U;

    pwm_cfg.pwmMode          = CY_TCPWM_PWM_MODE_PWM;
    pwm_cfg.clockPrescaler   = CY_TCPWM_PWM_PRESCALER_DIVBY_1;
    pwm_cfg.pwmAlignment     = CY_TCPWM_PWM_MODE_LEFT;
    pwm_cfg.period0          = period;
    pwm_cfg.compare0         = compare;
    pwm_cfg.compare1         = 0U;
    pwm_cfg.enableCompareSwap = false;
    pwm_cfg.interruptSources  = 0U;
    pwm_cfg.invertPWMOut      = 0U;
    pwm_cfg.invertPWMOutN     = 0U;
    pwm_cfg.killMode          = 0U;

    if (Cy_TCPWM_PWM_Init(TCPWM, cnt_num, &pwm_cfg) != CY_TCPWM_SUCCESS) {
        return -1;
    }

    Cy_TCPWM_PWM_Enable(TCPWM, cnt_num);
    Cy_TCPWM_TriggerStart(TCPWM, 1UL << cnt_num);

    s_duty_pct[cfg->timer_id - 1][cfg->channel - 1] = cfg->duty_pct;

    return 0;
}

/**
 * @brief   反初始化 PWM 通道
 *
 * @param   timer_id  TCPWM 编号（从 1 开始）
 * @param   channel   Counter 编号（1~4）
 * @return  0=成功，-1=失败
 */
int zc_pwm_deinit(uint8_t timer_id, uint8_t channel)
{
    if ((timer_id < 1) || (timer_id > TCPWM_INST_MAX) ||
        (channel < 1)  || (channel > TCPWM_CNT_PER_INST)) {
        return -1;
    }

    uint32_t cnt_num = (uint32_t)(channel - 1);

    Cy_TCPWM_PWM_Disable(TCPWM, cnt_num);
    Cy_TCPWM_PWM_DeInit(TCPWM, cnt_num, NULL);

    s_duty_pct[timer_id - 1][channel - 1] = 0U;
    return 0;
}

/**
 * @brief   设置 PWM 占空比
 *
 * @param   timer_id   TCPWM 编号
 * @param   channel    Counter 编号
 * @param   duty_pct   占空比百分比（0~100）
 * @return  0=成功，-1=失败
 */
int zc_pwm_set_duty(uint8_t timer_id, uint8_t channel, uint8_t duty_pct)
{
    if ((timer_id < 1) || (timer_id > TCPWM_INST_MAX) ||
        (channel < 1)  || (channel > TCPWM_CNT_PER_INST) ||
        (duty_pct > 100U)) {
        return -1;
    }

    uint32_t cnt_num = (uint32_t)(channel - 1);
    uint32_t period = Cy_TCPWM_PWM_GetPeriod0(TCPWM, cnt_num);
    uint32_t compare = (period * (uint32_t)duty_pct) / 100U;

    Cy_TCPWM_PWM_SetCompare0(TCPWM, cnt_num, compare);
    s_duty_pct[timer_id - 1][channel - 1] = duty_pct;

    return 0;
}

/**
 * @brief   设置 PWM 频率
 *
 * @param   timer_id   TCPWM 编号
 * @param   channel    Counter 编号
 * @param   freq_hz    频率（Hz）
 * @return  0=成功，-1=失败
 */
int zc_pwm_set_freq(uint8_t timer_id, uint8_t channel, uint32_t freq_hz)
{
    if ((timer_id < 1) || (timer_id > TCPWM_INST_MAX) ||
        (channel < 1)  || (channel > TCPWM_CNT_PER_INST) ||
        (freq_hz == 0U)) {
        return -1;
    }

    uint32_t cnt_num = (uint32_t)(channel - 1);
    uint32_t period = TCPWM_CLOCK_HZ / freq_hz;
    if (period == 0U) {
        return -1;
    }

    Cy_TCPWM_PWM_SetPeriod0(TCPWM, cnt_num, period);

    /* 重新计算并设置占空比 */
    uint32_t compare = (period * (uint32_t)s_duty_pct[timer_id - 1][channel - 1]) / 100U;
    Cy_TCPWM_PWM_SetCompare0(TCPWM, cnt_num, compare);

    return 0;
}

/**
 * @brief   启动 PWM 输出
 *
 * @param   timer_id   TCPWM 编号
 * @param   channel    Counter 编号
 * @return  0=成功，-1=失败
 */
int zc_pwm_start(uint8_t timer_id, uint8_t channel)
{
    if ((timer_id < 1) || (timer_id > TCPWM_INST_MAX) ||
        (channel < 1)  || (channel > TCPWM_CNT_PER_INST)) {
        return -1;
    }

    uint32_t cnt_num = (uint32_t)(channel - 1);

    Cy_TCPWM_TriggerStart(TCPWM, 1UL << cnt_num);
    Cy_TCPWM_PWM_Enable(TCPWM, cnt_num);

    return 0;
}

/**
 * @brief   停止 PWM 输出
 *
 * @param   timer_id   TCPWM 编号
 * @param   channel    Counter 编号
 * @return  0=成功，-1=失败
 */
int zc_pwm_stop(uint8_t timer_id, uint8_t channel)
{
    if ((timer_id < 1) || (timer_id > TCPWM_INST_MAX) ||
        (channel < 1)  || (channel > TCPWM_CNT_PER_INST)) {
        return -1;
    }

    uint32_t cnt_num = (uint32_t)(channel - 1);

    Cy_TCPWM_PWM_Disable(TCPWM, cnt_num);
    Cy_TCPWM_TriggerStopOrKill(TCPWM, 1UL << cnt_num);

    return 0;
}

#endif /* BSP_USING_PWM */
