/**
 * @file    drv_adc.c
 * @brief   ADC 外设驱动（GD32W51x）
 *
 * @author  zc_team
 * @date    2026-08-14
 * @version v1.0
 *
 * 使用 GD32 标准库 API 实现 zc_adc_api.h 接口。
 * GD32W51x 只有单个 ADC 实例（宏 ADC，对应 RCU_ADC），固定 12-bit 分辨率，
 * 没有 adc_resolution_config/adc_calibration_enable/adc_mode_config 等
 * 多实例系列才有的接口，adc_regular_channel_config() 签名也没有 adc_periph
 * 参数（已通过阅读 gd32w51x_adc.h 确认）。
 *
 * zc_adc_api.h 中的 zc_adc_cfg_t.id 字段仍保留（其它芯片用于区分多个 ADC
 * 实例），这里固定只接受 id=1，对应板上唯一的 ADC。
 */

#include "gd32w51x.h"
#include "zc_adc_api.h"
#include <string.h>

#ifdef BSP_USING_ADC

/*======================== 私有常量 ================================*/

/** @brief ADC 实例数量：GD32W51x 只有 1 个 ADC 实例 */
#define ADC_INST_MAX  1

/** @brief ADC 分辨率（bit），固定 12-bit（无 resolution 配置接口）*/
#define ADC_RESOLUTION_BIT  12U

/*======================== 私有变量 ================================*/

/** @brief 存储 ADC 参考电压（mV）*/
static uint32_t s_vref_mv = 3300U;

/*======================== 私有函数 ================================*/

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
        ADC_SAMPLETIME_14POINT5,    /**< ZC_ADC_SAMPLETIME_15  */
        ADC_SAMPLETIME_27POINT5,    /**< ZC_ADC_SAMPLETIME_28  */
        ADC_SAMPLETIME_55POINT5,    /**< ZC_ADC_SAMPLETIME_56  */
        ADC_SAMPLETIME_83POINT5,    /**< ZC_ADC_SAMPLETIME_84  */
        ADC_SAMPLETIME_111POINT5,   /**< ZC_ADC_SAMPLETIME_112 */
        ADC_SAMPLETIME_143POINT5,   /**< ZC_ADC_SAMPLETIME_144 */
        ADC_SAMPLETIME_479POINT5,   /**< ZC_ADC_SAMPLETIME_480 */
    };
    return map[st];
}

/*======================== 接口实现 ================================*/

/**
 * @brief   初始化 ADC 外设
 *
 * @param   cfg   ADC 配置（GD32W51x 只有 1 个 ADC 实例，id 必须为 1）
 * @return  0=成功，-1=失败
 */
int zc_adc_init(const zc_adc_cfg_t *cfg)
{
    if ((cfg == NULL) || (cfg->id != 1)) {
        return -1;
    }

    rcu_periph_clock_enable(RCU_ADC);

    /* 复位 ADC */
    adc_deinit();

    /* 配置 ADC 时钟分频 */
    adc_clock_config(ADC_ADCCK_HCLK_DIV6);

    /* 配置数据对齐（右对齐） */
    adc_data_alignment_config(ADC_DATAALIGN_RIGHT);

    /* 配置扫描模式（单通道） */
    adc_special_function_config(ADC_SCAN_MODE, DISABLE);
    adc_special_function_config(ADC_CONTINUOUS_MODE, DISABLE);

    /* 使能 ADC */
    adc_enable();

    /* 等待 ADC 稳定 */
    uint32_t wait = 10000;
    while (wait > 0) {
        wait--;
    }

    /* 如果是默认 VREF 值（非0），更新 */
    if (cfg->vref_mv != 0) {
        s_vref_mv = cfg->vref_mv;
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
    if (id != 1) {
        return -1;
    }

    adc_deinit();
    return 0;
}

/**
 * @brief   ADC 单次采样（阻塞模式）
 *
 * @param   id        ADC 实例编号（必须为 1）
 * @param   channel   ADC 通道号
 * @param   raw       输出原始 ADC 值（0~4095）
 * @return  0=成功，-1=失败
 */
int zc_adc_sample(uint8_t id, uint8_t channel, uint32_t *raw)
{
    if ((id != 1) || (raw == NULL)) {
        return -1;
    }

    /* 配置规则通道（rank=0，单通道采样，无需序列长度配置） */
    adc_regular_channel_config(0, channel,
                               adc_sampletime_to_hal_static(ZC_ADC_SAMPLETIME_28));

    /* 软件触发转换 */
    adc_software_trigger_enable(ADC_REGULAR_CHANNEL);

    /* 等待转换完成 */
    uint32_t wait = 100000;
    while ((adc_flag_get(ADC_FLAG_EOC) == RESET) && (wait > 0)) {
        wait--;
    }
    if (wait == 0) {
        return -1;  /* 超时 */
    }

    /* 读取转换结果 */
    *raw = adc_regular_data_read();

    /* 清除标志 */
    adc_flag_clear(ADC_FLAG_EOC);

    return 0;
}

/**
 * @brief   ADC 采样并转换为毫伏值
 *
 * @param   id        ADC 实例编号（必须为 1）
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

    /* raw ∈ [0, 4095]，参考电压 = s_vref_mv mV */
    *mv = (raw * s_vref_mv) >> ADC_RESOLUTION_BIT;
    return 0;
}

#endif /* BSP_USING_ADC */
