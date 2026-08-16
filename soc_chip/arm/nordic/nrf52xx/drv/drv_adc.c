/**
 * @file    drv_adc.c
 * @brief   ADC 外设驱动（Nordic nRF52xx 系列）
 *
 * @author  zc_team
 * @date    2026-07-19
 * @version v1.0
 *
 * 支持芯片：nRF52810 / nRF52832 / nRF52840
 *
 * 使用 Nordic nRF5 SDK HAL API（nrf_saadc.h）实现：
 * - nRF52xx 使用 SAADC（Successive Approximation ADC）
 * - 支持 8/10/12/14-bit 分辨率
 * - 最多 8 个通道（nRF52840 支持 8 个）
 * - 本驱动使用阻塞轮询模式，不使用中断
 */

/*======================== 芯片 HAL 头文件 ==========================*/
#include "nrf.h"
#include "nrf_saadc.h"

#include "zc_adc_api.h"
#include <string.h>

#ifdef BSP_USING_ADC

/*======================== 私有常量 ================================*/

/** @brief SAADC 实例数量（nRF52xx 只有一个 SAADC）*/
#define ADC_INST_MAX  1

/** @brief SAADC 最大通道数 */
#define SAADC_CH_MAX  8

/** @brief ADC 分辨率（bit），默认 12-bit */
#define ADC_RESOLUTION_BIT  12U

/*======================== 私有变量 ================================*/

/** @brief SAADC 外设指针 */
static NRF_SAADC_Type * const s_p_saadc = NRF_SAADC;

/** @brief 记录 SAADC 是否已初始化 */
static uint8_t s_initialized = 0;

/** @brief 存储参考电压（mV）*/
static uint32_t s_vref_mv = 3300U;

/** @brief SAADC 采样缓冲区 */
static nrf_saadc_value_t s_sample_buf[SAADC_CH_MAX];

/*======================== 私有函数 ================================*/

/**
 * @brief   将统一采样时间枚举转换为 SAADC 采样时间
 *
 * @param   st   统一采样时间枚举
 * @return  SAADC 采样时间（微秒）
 */
static nrf_saadc_acqtime_t adc_sampletime_to_nrf_static(zc_adc_sampletime_t st)
{
    /* nRF SAADC 采样时间：3/5/10/15/20/40/80/200 us */
    static const nrf_saadc_acqtime_t map[] = {
        NRF_SAADC_SAMPLE_TIME_3US,      /**< ZC_ADC_SAMPLETIME_3   */
        NRF_SAADC_SAMPLE_TIME_5US,      /**< ZC_ADC_SAMPLETIME_15  */
        NRF_SAADC_SAMPLE_TIME_10US,     /**< ZC_ADC_SAMPLETIME_28  */
        NRF_SAADC_SAMPLE_TIME_15US,     /**< ZC_ADC_SAMPLETIME_56  */
        NRF_SAADC_SAMPLE_TIME_20US,     /**< ZC_ADC_SAMPLETIME_84  */
        NRF_SAADC_SAMPLE_TIME_40US,     /**< ZC_ADC_SAMPLETIME_112 */
        NRF_SAADC_SAMPLE_TIME_80US,     /**< ZC_ADC_SAMPLETIME_144 */
        NRF_SAADC_SAMPLE_TIME_200US,    /**< ZC_ADC_SAMPLETIME_480 */
    };
    return map[st];
}

/**
 * @brief   将 ZC ADC 通道号转换为 SAADC 输入引脚
 *
 * @param   channel   ZC ADC 通道号（0~7）
 * @return  SAADC 输入引脚
 */
static nrf_saadc_input_t adc_channel_to_nrf_static(uint8_t channel)
{
    /* nRF52xx SAADC 通道 0~7 对应 AIN0~AIN7 */
    static const nrf_saadc_input_t map[] = {
        NRF_SAADC_INPUT_AIN0,
        NRF_SAADC_INPUT_AIN1,
        NRF_SAADC_INPUT_AIN2,
        NRF_SAADC_INPUT_AIN3,
        NRF_SAADC_INPUT_AIN4,
        NRF_SAADC_INPUT_AIN5,
        NRF_SAADC_INPUT_AIN6,
        NRF_SAADC_INPUT_AIN7,
    };

    if (channel >= SAADC_CH_MAX) {
        return NRF_SAADC_INPUT_DISABLED;
    }
    return map[channel];
}

/*======================== 接口实现 ================================*/

/**
 * @brief   初始化 SAADC 外设
 *
 * @param   cfg   ADC 配置
 * @return  0=成功，-1=失败
 */
int zc_adc_init(const zc_adc_cfg_t *cfg)
{
    if ((cfg == NULL) || (cfg->id < 1) || (cfg->id > ADC_INST_MAX)) {
        return -1;
    }

    if (cfg->channel >= SAADC_CH_MAX) {
        return -1;
    }

    /* 设置分辨率（12-bit） */
    nrf_saadc_resolution_set(s_p_saadc, NRF_SAADC_RESOLUTION_12BIT);

    /* 初始化通道 */
    nrf_saadc_channel_config_t ch_cfg;
    memset(&ch_cfg, 0, sizeof(ch_cfg));

    ch_cfg.gain           = NRF_SAADC_GAIN1_6;        /* 增益 1/6 */
    ch_cfg.reference      = NRF_SAADC_REFERENCE_INTERNAL; /* 内部参考 0.6V */
    ch_cfg.acq_time       = adc_sampletime_to_nrf_static(cfg->sampletime);
    ch_cfg.mode           = NRF_SAADC_MODE_SINGLE_ENDED;

    nrf_saadc_channel_init(s_p_saadc, cfg->channel, &ch_cfg);
    nrf_saadc_channel_input_set(s_p_saadc, cfg->channel,
                                adc_channel_to_nrf_static(cfg->channel),
                                NRF_SAADC_INPUT_DISABLED);

    /* 使能 SAADC */
    nrf_saadc_enable(s_p_saadc);

    /* 保存参考电压 */
    if (cfg->vref_mv != 0) {
        s_vref_mv = cfg->vref_mv;
    }

    s_initialized = 1;
    return 0;
}

/**
 * @brief   反初始化 SAADC 外设
 *
 * @param   id   ADC 实例编号
 * @return  0=成功，-1=失败
 */
int zc_adc_deinit(uint8_t id)
{
    if ((id < 1) || (id > ADC_INST_MAX)) {
        return -1;
    }

    nrf_saadc_disable(s_p_saadc);
    s_initialized = 0;
    return 0;
}

/**
 * @brief   SAADC 单次采样（阻塞模式）
 *
 * @param   id        ADC 实例编号
 * @param   channel   ADC 通道号（0~7）
 * @param   raw       输出原始 ADC 值
 * @return  0=成功，-1=失败
 */
int zc_adc_sample(uint8_t id, uint8_t channel, uint32_t *raw)
{
    if ((id < 1) || (id > ADC_INST_MAX) || (raw == NULL)) {
        return -1;
    }

    if (!s_initialized) {
        return -1;
    }

    if (channel >= SAADC_CH_MAX) {
        return -1;
    }

    /* 清除事件 */
    nrf_saadc_event_clear(s_p_saadc, NRF_SAADC_EVENT_END);
    nrf_saadc_event_clear(s_p_saadc, NRF_SAADC_EVENT_STARTED);

    /* 设置缓冲区 */
    nrf_saadc_buffer_init(s_p_saadc, s_sample_buf, 1);

    /* 触发 START 任务 */
    nrf_saadc_task_trigger(s_p_saadc, NRF_SAADC_TASK_START);

    /* 等待 STARTED 事件 */
    uint32_t elapsed = 0;
    while (!nrf_saadc_event_check(s_p_saadc, NRF_SAADC_EVENT_STARTED)) {
        volatile uint32_t delay = 0;
        for (delay = 0; delay < 1000; delay++);
        elapsed++;
        if (elapsed >= 100) {
            return -1;
        }
    }

    /* 触发 SAMPLE 任务 */
    nrf_saadc_task_trigger(s_p_saadc, NRF_SAADC_TASK_SAMPLE);

    /* 等待 END 事件 */
    elapsed = 0;
    while (!nrf_saadc_event_check(s_p_saadc, NRF_SAADC_EVENT_END)) {
        volatile uint32_t delay = 0;
        for (delay = 0; delay < 1000; delay++);
        elapsed++;
        if (elapsed >= 100) {
            return -1;
        }
    }

    /* 获取结果 */
    *raw = (uint32_t)nrf_saadc_result_get(s_p_saadc);

    return 0;
}

/**
 * @brief   SAADC 采样并转换为毫伏值
 *
 * @param   id        ADC 实例编号
 * @param   channel   ADC 通道号
 * @param   mv        输出毫伏值
 * @return  0=成功，-1=失败
 */
int zc_adc_sample_mv(uint8_t id, uint8_t channel, uint32_t *mv)
{
    uint32_t raw = 0;
    if (zc_adc_sample(id, channel, &raw) != 0) {
        return -1;
    }

    /*
     * nRF SAADC 12-bit 分辨率，增益 1/6，内部参考 0.6V：
     * V(p) = (raw / 4095) * (0.6V * (1/增益)) = (raw / 4095) * 3.6V
     * 但用户可能使用不同的 VREF，所以使用 s_vref_mv 计算：
     * mV = raw * s_vref_mv / 4095
     */
    *mv = (raw * s_vref_mv) >> ADC_RESOLUTION_BIT;
    return 0;
}

#endif /* BSP_USING_ADC */
