/**
 * @file    drv_pwm.c
 * @brief   PWM 外设驱动（Nordic nRF52xx 系列）
 *
 * @author  zc_team
 * @date    2026-07-19
 * @version v1.0
 *
 * 支持芯片：nRF52810 / nRF52832 / nRF52840
 *
 * 使用 Nordic nRF5 SDK HAL API（nrf_pwm.h）实现：
 * - nRF52xx 使用 PWM 模块
 * - 实例数量：nRF52810=1, nRF52832=2, nRF52840=3
 * - 每个 PWM 模块支持 2~4 个通道（取决于配置）
 * - 本驱动使用阻塞轮询模式，不使用中断
 *
 * 注意：
 * - nRF52810 不支持 PWM（无 PWM 外设）
 * - nRF52832 有 2 个 PWM 实例（PWM0, PWM1）
 * - nRF52840 有 3 个 PWM 实例（PWM0, PWM1, PWM2, PWM3）
 */

/*======================== 芯片 HAL 头文件 ==========================*/
#include "nrf.h"
#include "nrf_pwm.h"

#include "zc_pwm_api.h"
#include <string.h>

#ifdef BSP_USING_PWM

/*======================== 私有常量 ================================*/

/** @brief PWM 实例数量 */
#if defined(NRF52840_XXAA)
#define PWM_INST_MAX  3
#elif defined(NRF52832_XXAA)
#define PWM_INST_MAX  2
#elif defined(NRF52810_XXAA)
#define PWM_INST_MAX  0   /* nRF52810 无 PWM */
#else
#define PWM_INST_MAX  2
#endif

/** @brief PWM 时钟频率（Hz）*/
#define PWM_BASE_CLK_HZ  16000000U   /* 16 MHz */

/** @brief PWM 序列长度（每个通道一个值）*/
#define PWM_SEQ_LEN  4

/*======================== 私有变量 ================================*/

/** @brief PWM 外设基址映射（索引 0=PWM0）*/
static NRF_PWM_Type * const s_inst_map[] = {
#if PWM_INST_MAX >= 1
    NRF_PWM0,
#endif
#if PWM_INST_MAX >= 2
    NRF_PWM1,
#endif
#if PWM_INST_MAX >= 3
    NRF_PWM2,
#endif
};

/** @brief 记录各 PWM 实例是否已初始化 */
static uint8_t s_initialized[PWM_INST_MAX] = { 0 };

/** @brief PWM 序列值缓冲区（每个通道一个 15-bit 值）*/
static uint16_t s_seq_values[PWM_INST_MAX][PWM_SEQ_LEN];

/** @brief 记录各通道的 duty 值 */
static uint16_t s_duty_values[PWM_INST_MAX][PWM_SEQ_LEN];

/** @brief 记录各通道的周期值 */
static uint16_t s_period_values[PWM_INST_MAX];

/*======================== 私有函数 ================================*/

/**
 * @brief   将通道号（1~4）映射为 PWM 通道索引
 *
 * @param   ch   通道号（1~4）
 * @return  通道索引（0~3）
 */
static uint8_t pwm_channel_to_idx_static(uint8_t ch)
{
    return ch - 1;
}

/**
 * @brief   更新 PWM 序列
 *
 * @param   idx   PWM 实例索引
 */
static void pwm_update_seq_static(uint8_t idx)
{
    NRF_PWM_Type *p_pwm = s_inst_map[idx];

    /* 构建序列值：高 15 位为 duty，bit[14:0] 为比较值 */
    uint16_t seq_values[PWM_SEQ_LEN];
    for (uint8_t i = 0; i < PWM_SEQ_LEN; i++) {
        uint16_t duty = s_duty_values[idx][i];
        uint16_t period = s_period_values[idx];

        /* PWM 比较值 = period - duty（反向计数模式） */
        if (duty >= period) {
            seq_values[i] = 0;
        } else {
            seq_values[i] = (uint16_t)(period - duty);
        }
    }

    /* 设置序列 */
    nrf_pwm_seq_set(p_pwm, 0, &seq_values[0]);
}

/*======================== 接口实现 ================================*/

/**
 * @brief   初始化 PWM 输出通道
 *
 * @param   cfg   PWM 配置（timer_id 从 1 开始，channel 1~4）
 * @return  0=成功，-1=失败
 */
int zc_pwm_init(const zc_pwm_cfg_t *cfg)
{
    if ((cfg == NULL) || (cfg->timer_id < 1) || (cfg->timer_id > PWM_INST_MAX)
        || (cfg->channel < 1) || (cfg->channel > 4)) {
        return -1;
    }

    uint8_t idx = cfg->timer_id - 1;
    uint8_t ch_idx = pwm_channel_to_idx_static(cfg->channel);
    NRF_PWM_Type *p_pwm = s_inst_map[idx];

    /* 计算周期值 */
    uint32_t period = PWM_BASE_CLK_HZ / cfg->freq_hz;
    if (period > 32767) {
        period = 32767;  /* 15-bit 最大值 */
    }
    if (period < 2) {
        period = 2;
    }

    s_period_values[idx] = (uint16_t)period;

    /* 计算占空比值 */
    uint16_t duty = (uint16_t)((uint32_t)period * cfg->duty_pct / 100U);
    s_duty_values[idx][ch_idx] = duty;

    /* 初始化所有通道的默认值 */
    for (uint8_t i = 0; i < PWM_SEQ_LEN; i++) {
        if (s_duty_values[idx][i] == 0 && i != ch_idx) {
            s_duty_values[idx][i] = 0;
        }
    }

    /* 配置 PWM */
    nrf_pwm_configure(p_pwm,
                      NRF_PWM_CLK_16M,       /* 16 MHz 时钟 */
                      NRF_PWM_MODE_UP,        /* 向上计数 */
                      (uint16_t)period);      /* 周期（TOP 值） */

    /* 配置序列 */
    pwm_update_seq_static(idx);

    /* 设置序列阈值（可选） */
    nrf_pwm_seq_threshold_set(p_pwm, 0, 0, PWM_SEQ_LEN);

    /* 使能 PWM */
    nrf_pwm_enable(p_pwm);

    s_initialized[idx] = 1;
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
    if ((timer_id < 1) || (timer_id > PWM_INST_MAX)
        || (channel < 1) || (channel > 4)) {
        return -1;
    }

    uint8_t idx = timer_id - 1;
    NRF_PWM_Type *p_pwm = s_inst_map[idx];

    nrf_pwm_disable(p_pwm);
    s_initialized[idx] = 0;

    /* 清除 duty 值 */
    uint8_t ch_idx = pwm_channel_to_idx_static(channel);
    s_duty_values[idx][ch_idx] = 0;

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
    if ((timer_id < 1) || (timer_id > PWM_INST_MAX)
        || (channel < 1) || (channel > 4)) {
        return -1;
    }

    uint8_t idx = timer_id - 1;
    NRF_PWM_Type *p_pwm = s_inst_map[idx];

    if (!s_initialized[idx]) {
        return -1;
    }

    /* 更新序列并启动 */
    pwm_update_seq_static(idx);

    /* 触发 START 任务 */
    nrf_pwm_task_trigger(p_pwm, NRF_PWM_TASK_START);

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
    if ((timer_id < 1) || (timer_id > PWM_INST_MAX)
        || (channel < 1) || (channel > 4)) {
        return -1;
    }

    uint8_t idx = timer_id - 1;
    NRF_PWM_Type *p_pwm = s_inst_map[idx];

    /* 触发 STOP 任务 */
    nrf_pwm_task_trigger(p_pwm, NRF_PWM_TASK_STOP);

    return 0;
}

/**
 * @brief   设置 PWM 频率
 *
 * @param   timer_id  定时器编号
 * @param   channel   通道号
 * @param   freq_hz   目标频率（Hz）
 * @return  0=成功，-1=失败
 */
int zc_pwm_set_freq(uint8_t timer_id, uint8_t channel, uint32_t freq_hz)
{
    if ((timer_id < 1) || (timer_id > PWM_INST_MAX)
        || (channel < 1) || (channel > 4) || (freq_hz == 0)) {
        return -1;
    }

    uint8_t idx = timer_id - 1;
    NRF_PWM_Type *p_pwm = s_inst_map[idx];

    if (!s_initialized[idx]) {
        return -1;
    }

    /* 计算新的周期值 */
    uint32_t period = PWM_BASE_CLK_HZ / freq_hz;
    if (period > 32767) {
        period = 32767;
    }
    if (period < 2) {
        period = 2;
    }

    s_period_values[idx] = (uint16_t)period;

    /* 重新配置 PWM */
    nrf_pwm_configure(p_pwm,
                      NRF_PWM_CLK_16M,
                      NRF_PWM_MODE_UP,
                      (uint16_t)period);

    /* 更新序列 */
    pwm_update_seq_static(idx);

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
    if ((timer_id < 1) || (timer_id > PWM_INST_MAX)
        || (channel < 1) || (channel > 4) || (duty_pct > 100)) {
        return -1;
    }

    uint8_t idx = timer_id - 1;
    uint8_t ch_idx = pwm_channel_to_idx_static(channel);

    if (!s_initialized[idx]) {
        return -1;
    }

    /* 计算占空比值 */
    uint16_t duty = (uint16_t)((uint32_t)s_period_values[idx] * duty_pct / 100U);
    s_duty_values[idx][ch_idx] = duty;

    /* 更新序列 */
    pwm_update_seq_static(idx);

    return 0;
}

#endif /* BSP_USING_PWM */
