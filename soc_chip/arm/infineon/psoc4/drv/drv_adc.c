/**
 * @file    drv_adc.c
 * @brief   ADC 外设驱动（PSoC4）
 *
 * @author  zc_team
 * @date    2026-07-19
 * @version v1.0
 *
 * 使用 Infineon PSoC4 寄存器级 SAR ADC API 实现 zc_adc_api.h 接口。
 * PSoC4 使用 SAR（Successive Approximation Register）ADC 子系统。
 * 典型支持 SAR0 单实例，12-bit 分辨率，多通道。
 */

#include "cy_pdl.h"
#include "cy_device.h"
#include "zc_adc_api.h"
#include <string.h>

#ifdef BSP_USING_ADC

/*======================== 私有常量 ================================*/

/** @brief ADC 实例数量：PSoC4 通常只有 SAR0 */
#define ADC_INST_MAX  1

/** @brief ADC 分辨率（bit）*/
#define ADC_RESOLUTION_BIT  12U

/** @brief SAR 通道最大数量 */
#define SAR_CHANNEL_MAX  16U

/*======================== 私有变量 ================================*/

/** @brief SAR 基址映射 */
static SAR_Type * const s_sar_map[] = { SAR0 };

/** @brief 参考电压（mV）*/
static uint32_t s_vref_mv[ADC_INST_MAX] = { 3300U };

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

    SAR_Type *sar = s_sar_map[0];
    uint32_t ch = (uint32_t)cfg->channel;

    if (ch >= SAR_CHANNEL_MAX) {
        return -1;
    }

    /* 配置 SAR 采样控制：
     *  - 单次采样模式
     *  - 右对齐（12-bit 放在低位）
     */
    SAR_SAMPLE_CTRL(sar) = 0U;

    /* 设置采样时间（寄存器格式：采样时间 = value + 1 个 clk_sar 周期）*/
    uint32_t sample_time = 16U; /* 默认 17 个时钟周期 */
    SAR_SAMPLE_TIME01(sar) = sample_time | (sample_time << 8U);

    /* 使能目标通道 */
    SAR_CHAN_EN(sar) = (uint32_t)(1UL << ch);

    /* 配置通道：单端输入，12-bit */
    SAR_CHAN_CONFIG(sar, ch) = 0U;

    /* 如果提供了 VREF 值，存入 */
    if (cfg->vref_mv != 0U) {
        s_vref_mv[0] = cfg->vref_mv;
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

    SAR_Type *sar = s_sar_map[0];

    /* 禁用所有通道 */
    SAR_CHAN_EN(sar) = 0U;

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

    SAR_Type *sar = s_sar_map[0];
    uint32_t ch = (uint32_t)channel;

    if (ch >= SAR_CHANNEL_MAX) {
        return -1;
    }

    /* 确保目标通道已使能 */
    SAR_CHAN_EN(sar) = (uint32_t)(1UL << ch);

    /* 触发软件采样 */
    uint32_t sample_ctrl = SAR_SAMPLE_CTRL(sar);
    sample_ctrl |= (1UL << 31U);  /* SW_TRIGGER bit */
    SAR_SAMPLE_CTRL(sar) = sample_ctrl;

    /* 清除中断标志 */
    SAR_INTR(sar) = (uint32_t)(1UL << ch);

    /* 等待转换完成（EOC flag）*/
    uint32_t wait = 100000UL;
    while (((SAR_INTR(sar) & (uint32_t)(1UL << ch)) == 0UL) && (wait > 0UL)) {
        wait--;
    }

    if (wait == 0UL) {
        return -1; /* 超时 */
    }

    /* 读取结果并清除标志 */
    *raw = SAR_CHAN_RESULT(sar, ch) & 0x0FFFU;  /* 12-bit mask */
    SAR_INTR(sar) = (uint32_t)(1UL << ch);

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
    uint32_t raw = 0U;

    if (zc_adc_sample(id, channel, &raw) != 0) {
        return -1;
    }

    /* raw ∈ [0, 4095]，参考电压 = s_vref_mv mV */
    *mv = (raw * s_vref_mv[0]) >> ADC_RESOLUTION_BIT;

    return 0;
}

#endif /* BSP_USING_ADC */
