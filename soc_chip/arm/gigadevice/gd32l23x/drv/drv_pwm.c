/**
 * @file    drv_pwm.c
 * @brief   PWM 外设驱动（GD32L23x）
 *
 * @author  zc_team
 * @date    2026-08-14
 * @version v1.0
 *
 * 使用 GD32 标准库 API 实现 zc_pwm_api.h 接口。
 * GD32L23x 可用定时器为 TIMER1, TIMER2, TIMER5, TIMER6, TIMER8, TIMER11
 * （非连续编号，没有 TIMER0）。其中只有 TIMER1/TIMER2/TIMER8/TIMER11 支持
 * 通道输出比较功能（TIMER_CH_0~3），TIMER5/TIMER6 是基本定时器，不支持
 * timer_channel_output_config 等通道输出 API。
 *
 * 本驱动选用 TIMER1 和 TIMER2 作为 2 个 PWM 通用定时器（均挂载在 APB1 总线，
 * 时钟频率一致，实现最简单）。
 *
 * 第一期实现：仅支持基本 PWM 输出，不支持互补输出和死区。
 */

#include "gd32l23x.h"
#include "zc_pwm_api.h"
#include <string.h>

#ifdef BSP_USING_PWM

/*======================== 私有常量 ================================*/

/** @brief 定时器实例数量：本驱动选用 TIMER1、TIMER2（均支持通道输出比较）*/
#define TIM_INST_MAX  2

/**
 * GD32L23x 默认时钟配置（16M_IRC16M 方案）：
 * - CK_SYS = 16MHz (IRC16M)
 * - APB1 = AHB = 16MHz → TIMER1/TIMER2 挂载在 APB1 总线，时钟为 16MHz
 *   （当 APB1 预分频 != 1 时，定时器时钟会自动 ×2，本驱动假设 APB1=AHB，
 *   即预分频为 1，定时器时钟 = APB1 时钟）
 */
#define TIM_APB1_CLK_HZ  16000000U

/** @brief TIMER1、TIMER2 均挂载在 APB1 总线 */
#define IS_TIM_APB2(id)  (0)

/*======================== 私有变量 ================================*/

/** @brief 定时器外设基址映射（索引 0=TIMER1，索引 1=TIMER2）*/
static uint32_t const s_tim_map[] = {
    TIMER1, TIMER2,
};

/** @brief 记录各通道是否已配置 PWM 模式 */
static uint8_t s_channel_configured[TIM_INST_MAX][5];  /* channel 1~4 */

/*======================== 私有函数 ================================*/

/**
 * @brief   获取定时器 APB 时钟频率
 *
 * @param   timer_id  定时器编号（0=TIMER1，1=TIMER2）
 * @return  APB 时钟频率（Hz）
 */
static uint32_t tim_get_clk_hz_static(uint8_t timer_id)
{
    (void)timer_id;
    return TIM_APB1_CLK_HZ;
}

/**
 * @brief   使能指定定时器的时钟
 *
 * @param   timer_id  定时器编号（0=TIMER1，1=TIMER2）
 */
static void tim_clk_enable_static(uint8_t timer_id)
{
    switch (timer_id) {
    case 0:
        rcu_periph_clock_enable(RCU_TIMER1);
        break;
    case 1:
        rcu_periph_clock_enable(RCU_TIMER2);
        break;
    default:
        break;
    }
}

/**
 * @brief   将通道号（1~4）映射为 GD32 通道宏
 *
 * @param   ch   通道号（1~4）
 * @return  GD32 通道常量
 */
static uint32_t tim_channel_to_gd32_static(uint8_t ch)
{
    switch (ch) {
    case 1:
        return TIMER_CH_0;
    case 2:
        return TIMER_CH_1;
    case 3:
        return TIMER_CH_2;
    case 4:
        return TIMER_CH_3;
    default:
        return TIMER_CH_0;
    }
}

/*======================== 接口实现 ================================*/

/**
 * @brief   初始化 PWM 输出通道
 *
 * @param   cfg   PWM 配置（timer_id 从 0 开始，channel 1~4）
 * @return  0=成功，-1=失败
 */
int zc_pwm_init(const zc_pwm_cfg_t *cfg)
{
    if ((cfg == NULL) || (cfg->timer_id >= TIM_INST_MAX)
        || (cfg->channel < 1) || (cfg->channel > 4)) {
        return -1;
    }

    uint8_t tid = cfg->timer_id;
    uint8_t ch  = cfg->channel;

    tim_clk_enable_static(tid);

    uint32_t tim_periph = s_tim_map[tid];

    /* 复位定时器 */
    timer_deinit(tim_periph);

    /* 配置定时器基础参数 */
    timer_prescaler_config(tim_periph, 0, TIMER_PSC_RELOAD_NOW);
    timer_autoreload_value_config(tim_periph, 65535U);
    timer_auto_reload_shadow_enable(tim_periph);

    /* 配置 PWM 通道输出参数（输出使能 + 极性高电平有效） */
    timer_oc_parameter_struct oc_cfg;
    timer_channel_output_struct_para_init(&oc_cfg);
    oc_cfg.outputstate = TIMER_CCX_ENABLE;
    oc_cfg.ocpolarity  = TIMER_OC_POLARITY_HIGH;
    timer_channel_output_config(tim_periph, tim_channel_to_gd32_static(ch),
                                &oc_cfg);

    /* 设置初始脉冲宽度为 0 */
    timer_channel_output_pulse_value_config(tim_periph,
                                            tim_channel_to_gd32_static(ch),
                                            0);

    /* 配置输出模式参数 */
    timer_channel_output_mode_config(tim_periph, tim_channel_to_gd32_static(ch),
                                     TIMER_OC_MODE_PWM0);

    /* 使能定时器 */
    timer_enable(tim_periph);

    /* 更新频率和占空比 */
    if (cfg->freq_hz > 0) {
        zc_pwm_set_freq(tid, ch, cfg->freq_hz);
    }
    if (cfg->duty_pct <= 100) {
        zc_pwm_set_duty(tid, ch, cfg->duty_pct);
    }

    s_channel_configured[tid][ch] = 1;
    return 0;
}

/**
 * @brief   反初始化 PWM 通道
 *
 * @param   timer_id  定时器编号
 * @param   channel   通道号
 * @return  0=成功，-1=失败
 */
int zc_pwm_deinit(uint8_t timer_id, uint8_t channel)
{
    if ((timer_id >= TIM_INST_MAX)
        || (channel < 1) || (channel > 4)) {
        return -1;
    }

    timer_deinit(s_tim_map[timer_id]);
    s_channel_configured[timer_id][channel] = 0;
    return 0;
}

/**
 * @brief   启动 PWM 输出
 *
 * @param   timer_id  定时器编号
 * @param   channel   通道号
 * @return  0=成功，-1=失败
 */
int zc_pwm_start(uint8_t timer_id, uint8_t channel)
{
    if ((timer_id >= TIM_INST_MAX)
        || (channel < 1) || (channel > 4)) {
        return -1;
    }

    if (s_channel_configured[timer_id][channel] == 0) {
        return -1;
    }

    /* 使能通道输出 */
    timer_channel_output_state_config(s_tim_map[timer_id],
                                      tim_channel_to_gd32_static(channel),
                                      TIMER_CCX_ENABLE);

    /* 使能定时器 */
    timer_enable(s_tim_map[timer_id]);
    return 0;
}

/**
 * @brief   停止 PWM 输出
 *
 * @param   timer_id  定时器编号
 * @param   channel   通道号
 * @return  0=成功，-1=失败
 */
int zc_pwm_stop(uint8_t timer_id, uint8_t channel)
{
    if ((timer_id >= TIM_INST_MAX)
        || (channel < 1) || (channel > 4)) {
        return -1;
    }

    timer_channel_output_state_config(s_tim_map[timer_id],
                                      tim_channel_to_gd32_static(channel),
                                      TIMER_CCX_DISABLE);
    return 0;
}

/**
 * @brief   设置 PWM 频率
 *
 * @param   timer_id   定时器编号
 * @param   channel    通道号
 * @param   freq_hz   目标频率（Hz）
 * @return  0=成功，-1=失败
 */
int zc_pwm_set_freq(uint8_t timer_id, uint8_t channel, uint32_t freq_hz)
{
    if ((timer_id >= TIM_INST_MAX)
        || (channel < 1) || (channel > 4) || (freq_hz == 0)) {
        return -1;
    }

    uint32_t clk_hz = tim_get_clk_hz_static(timer_id);
    uint32_t arr    = clk_hz / freq_hz;

    if (arr == 0) {
        arr = 1;
    }
    arr--;  /* ARR = (clk / freq) - 1 */

    /* 如果 ARR 超过 16-bit，使用预分频器 */
    uint32_t psc = 0;
    while (arr > 65535UL) {
        psc++;
        arr = (clk_hz / (psc + 1)) / freq_hz - 1;
        if (psc > 65535UL) {
            return -1;  /* 频率过低，无法实现 */
        }
    }

    uint32_t tim_periph = s_tim_map[timer_id];
    timer_prescaler_config(tim_periph, psc, TIMER_PSC_RELOAD_NOW);
    timer_autoreload_value_config(tim_periph, arr);
    timer_channel_output_pulse_value_config(tim_periph,
                                            tim_channel_to_gd32_static(channel),
                                            0);
    return 0;
}

/**
 * @brief   设置 PWM 占空比
 *
 * @param   timer_id   定时器编号
 * @param   channel    通道号
 * @param   duty_pct   占空比（0~100）
 * @return  0=成功，-1=失败
 */
int zc_pwm_set_duty(uint8_t timer_id, uint8_t channel, uint8_t duty_pct)
{
    if ((timer_id >= TIM_INST_MAX)
        || (channel < 1) || (channel > 4) || (duty_pct > 100)) {
        return -1;
    }

    uint32_t tim_periph = s_tim_map[timer_id];
    uint32_t arr        = timer_counter_read(tim_periph);
    if (arr == 0) {
        arr = 65535U;
    }
    uint32_t pulse = (uint32_t)((uint64_t)arr * duty_pct / 100U);

    timer_channel_output_pulse_value_config(tim_periph,
                                            tim_channel_to_gd32_static(channel),
                                            pulse);
    return 0;
}

#endif /* BSP_USING_PWM */
