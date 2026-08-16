/**
 * @file    drv_adc.c
 * @brief   ADC 外设驱动（GD32VF10x, RISC-V）
 *
 * 使用 GD32VF103 标准库 API 实现 zc_adc_api.h 接口。
 * GD32VF103 支持 ADC0 ~ ADC1 共 2 个实例。
 */

#include "gd32vf103.h"
#include "zc_adc_api.h"
#include <string.h>

#ifdef BSP_USING_ADC

#define ADC_INST_MAX  2

static uint32_t const s_inst_map[] = {
    ADC0, ADC1,
};

static void adc_clk_enable_static(uint8_t id)
{
    switch (id) {
    case 1: rcu_periph_clock_enable(RCU_ADC0); break;
    case 2: rcu_periph_clock_enable(RCU_ADC1); break;
    default: break;
    }
}

int zc_adc_init(const zc_adc_cfg_t *cfg)
{
    if ((cfg == NULL) || (cfg->id < 1) || (cfg->id > ADC_INST_MAX)) return -1;
    adc_clk_enable_static(cfg->id);
    uint32_t adc_periph = s_inst_map[cfg->id - 1];
    adc_deinit(adc_periph);
    adc_mode_config(ADC_MODE_FREE);
    adc_special_function_config(adc_periph, ADC_CONTINUOUS_MODE, DISABLE);
    adc_special_function_config(adc_periph, ADC_SCAN_MODE, DISABLE);
    adc_data_alignment_config(adc_periph, ADC_DATAALIGN_RIGHT);
    adc_channel_length_config(adc_periph, ADC_ROUTINE_CHANNEL, 1U);
    adc_enable(adc_periph);
    uint32_t delay = 0xFFFF;
    while (delay--) { asm volatile("nop"); }
    adc_calibration_enable(adc_periph);
    return 0;
}

int zc_adc_deinit(uint8_t id)
{
    if ((id < 1) || (id > ADC_INST_MAX)) return -1;
    adc_deinit(s_inst_map[id - 1]);
    return 0;
}

int zc_adc_read_channel(uint8_t id, uint8_t channel, uint32_t *value)
{
    if ((id < 1) || (id > ADC_INST_MAX) || (value == NULL)) return -1;
    uint32_t adc_periph = s_inst_map[id - 1];
    adc_regular_channel_config(adc_periph, 0U, (uint8_t)channel, ADC_SAMPLETIME_55POINT5);
    adc_software_trigger_enable(adc_periph, ADC_ROUTINE_CHANNEL);
    while (RESET == adc_flag_get(adc_periph, ADC_FLAG_EOC)) {}
    *value = adc_routine_data_read(adc_periph);
    return 0;
}

#endif /* BSP_USING_ADC */
