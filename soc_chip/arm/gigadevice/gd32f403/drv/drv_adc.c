/**
 * @file    drv_adc.c
 * @brief   ADC 外设驱动（GD32F3xx）
 *
 * @author  zc_team
 * @date    2026-07-19
 * @version v1.0
 *
 * 使用 GD32 标准库 API 实现 zc_adc_api.h 接口。
 * GD32F3xx 支持 ADC0 ~ ADC2 共 3 个实例，12-bit 分辨率。
 */

#include "gd32f403.h"
#include "zc_adc_api.h"
#include <string.h>

#ifdef BSP_USING_ADC

/*======================== 私有常量 ================================*/

/** @brief ADC 实例数量：GD32F3xx 支持 ADC0~ADC2 */
#define ADC_INST_MAX  3

/** @brief ADC 分辨率（bit），默认 12-bit */
#define ADC_RESOLUTION_BIT  12U

/*======================== 私有变量 ================================*/

/** @brief ADC 外设基址映射（索引 0=ADC0）*/
static uint32_t const s_inst_map[] = {
    ADC0, ADC1, ADC2,
};

/** @brief 存储各 ADC 实例的参考电压（mV）*/
static uint32_t s_vref_mv[ADC_INST_MAX] = { 3300U, 3300U, 3300U };

/*======================== 私有函数 ================================*/

/**
 * @brief   使能指定 ADC 的时钟
 *
 * @param   id   ADC 实例编号（1=ADC0, 2=ADC1, 3=ADC2）
 */
static void adc_clk_enable_static(uint8_t id)
{
    switch (id) {
    case 1:
        rcu_periph_clock_enable(RCU_ADC0);
        break;
    case 2:
        rcu_periph_clock_enable(RCU_ADC1);
        break;
    case 3:
        rcu_periph_clock_enable(RCU_ADC2);
        break;
    default:
        break;
    }
}

/**
 * @brief   将统一采样时间枚举转换为 GD32 常量
 *
 * @param   st   统一采样时间枚举
 * @return  GD32 采样时间常量
 */
static uint32_t adc_sampletime_to_hal_static(zc_adc_sampletime_t st)
{
    static const uint32_t map[] = {
        ADC_SAMPLETIME_1POINT5,     /**< ZC_ADC_SAMPLETIME_3   */
        ADC_SAMPLETIME_7POINT5,     /**< ZC_ADC_SAMPLETIME_15  */
        ADC_SAMPLETIME_13POINT5,    /**< ZC_ADC_SAMPLETIME_28  */
        ADC_SAMPLETIME_28POINT5,    /**< ZC_ADC_SAMPLETIME_56  */
        ADC_SAMPLETIME_41POINT5,    /**< ZC_ADC_SAMPLETIME_84  */
        ADC_SAMPLETIME_55POINT5,    /**< ZC_ADC_SAMPLETIME_112 */
        ADC_SAMPLETIME_71POINT5,    /**< ZC_ADC_SAMPLETIME_144 */
        ADC_SAMPLETIME_239POINT5,   /**< ZC_ADC_SAMPLETIME_480 */
    };
    return map[st];
}

/*======================== 接口实现 ================================*/

/**
 * @brief   初始化 ADC 外设
 *
 * @param   cfg   ADC 配置
 * @return  0=成功，-1=失败
 */
int zc_adc_init(const zc_adc_cfg_t *cfg)
{
    if ((cfg == NULL) || (cfg->id < 1) || (cfg->id > ADC_INST_MAX)) {
        return -1;
    }

    adc_clk_enable_static(cfg->id);

    uint32_t adc_periph = s_inst_map[cfg->id - 1];

    /* 复位 ADC */
    adc_deinit(adc_periph);

    /* 配置 ADC 模式 */
    adc_mode_config(ADC_MODE_FREE);

    /* 配置分辨率（12-bit） */
    adc_resolution_config(adc_periph, ADC_RESOLUTION_12B);

    /* 配置数据对齐（右对齐） */
    adc_data_alignment_config(adc_periph, ADC_DATAALIGN_RIGHT);

    /* 配置扫描模式（单通道） */
    adc_special_function_config(adc_periph, ADC_SCAN_MODE, DISABLE);
    adc_special_function_config(adc_periph, ADC_CONTINUOUS_MODE, DISABLE);

    /* 使能 ADC */
    adc_enable(adc_periph);

    /* 等待 ADC 稳定 */
    uint32_t wait = 10000;
    while ((adc_flag_get(adc_periph, ADC_FLAG_STAB) == RESET) && (wait > 0)) {
        wait--;
    }

    /* ADC 校准 */
    adc_calibration_enable(adc_periph);

    /* 如果是默认 VREF 值（非0），更新 */
    if (cfg->vref_mv != 0) {
        s_vref_mv[cfg->id - 1] = cfg->vref_mv;
    }

    return 0;
}

/**
 * @brief   反初始化 ADC 外设
 *
 * @param   id   ADC 实例编号
 * @return  0=成功，-1=失败
 */
int zc_adc_deinit(uint8_t id)
{
    if ((id < 1) || (id > ADC_INST_MAX)) {
        return -1;
    }

    adc_deinit(s_inst_map[id - 1]);
    return 0;
}

/**
 * @brief   ADC 单次采样（阻塞模式）
 *
 * @param   id        ADC 实例编号
 * @param   channel   ADC 通道号
 * @param   raw       输出原始 ADC 值（0~4095）
 * @return  0=成功，-1=失败
 */
int zc_adc_sample(uint8_t id, uint8_t channel, uint32_t *raw)
{
    if ((id < 1) || (id > ADC_INST_MAX) || (raw == NULL)) {
        return -1;
    }

    uint32_t adc_periph = s_inst_map[id - 1];

    /* 配置通道采样时间 */
    adc_channel_sampling_time_config(adc_periph, (uint8_t)channel,
                                     ADC_SAMPLETIME_13POINT5);

    /* 配置规则通道 */
    adc_channel_config(adc_periph, (uint8_t)channel, ADC_INSERTED_CHANNEL_DISABLE);

    /* 软件触发转换 */
    adc_software_trigger_enable(adc_periph, ADC_REGULAR_CHANNEL);

    /* 等待转换完成 */
    uint32_t wait = 100000;
    while ((adc_flag_get(adc_periph, ADC_FLAG_EOC) == RESET) && (wait > 0)) {
        wait--;
    }
    if (wait == 0) {
        return -1;  /* 超时 */
    }

    /* 读取转换结果 */
    *raw = adc_data_read(adc_periph);

    /* 清除标志 */
    adc_flag_clear(adc_periph, ADC_FLAG_EOC);

    return 0;
}

/**
 * @brief   ADC 采样并转换为毫伏值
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

    /* raw ∈ [0, 4095]，参考电压 = s_vref_mv[id-1] mV */
    *mv = (raw * s_vref_mv[id - 1]) >> ADC_RESOLUTION_BIT;
    return 0;
}

#endif /* BSP_USING_ADC */
