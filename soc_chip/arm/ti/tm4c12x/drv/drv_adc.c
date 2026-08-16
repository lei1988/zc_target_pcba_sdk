#include "zc_adc_api.h"
#include "tm4c12x_hal_conf.h"
#include <string.h>

#ifdef BSP_USING_ADC

#define ADC_INST_MAX  2

/* TM4C12x ADC 基址映射表 */
static uint32_t const s_inst_map[] = {
    ADC0_BASE,
    ADC1_BASE,
};

static uint32_t s_vref_mv[ADC_INST_MAX];

static void adc_clk_enable(uint8_t id)
{
    switch (id) {
    case 1: SysCtlPeripheralEnable(SYSCTL_PERIPH_ADC0); break;
    case 2: SysCtlPeripheralEnable(SYSCTL_PERIPH_ADC1); break;
    default: break;
    }
}

int zc_adc_init(const zc_adc_cfg_t *cfg)
{
    if (!cfg || cfg->id < 1 || cfg->id > ADC_INST_MAX) return -1;

    adc_clk_enable(cfg->id);
    s_vref_mv[cfg->id - 1] = cfg->vref_mv ? cfg->vref_mv : 3300;

    uint32_t ui32Base = s_inst_map[cfg->id - 1];

    /* 配置 ADC 采样序列（使用序列 0，优先级最高）*/
    ADCSequenceConfigure(ui32Base, 0, ADC_TRIGGER_PROCESSOR, 0);

    /* 配置采样序列的步进 */
    ADCSequenceStepConfigure(ui32Base, 0, 0,
                             (cfg->channel << 0) | ADC_CTL_CH0 |
                             ADC_CTL_IE | ADC_CTL_END);

    /* 使能采样序列 */
    ADCSequenceEnable(ui32Base, 0);

    return 0;
}

int zc_adc_deinit(uint8_t id)
{
    if (id < 1 || id > ADC_INST_MAX) return -1;

    uint32_t ui32Base = s_inst_map[id - 1];

    /* 禁用采样序列 */
    ADCSequenceDisable(ui32Base, 0);
    return 0;
}

int zc_adc_sample(uint8_t id, uint8_t channel, uint32_t *raw)
{
    if (id < 1 || id > ADC_INST_MAX || !raw) return -1;

    uint32_t ui32Base = s_inst_map[id - 1];

    /* 触发处理器采样 */
    ADCProcessorTrigger(ui32Base, 0);

    /* 等待采样完成 */
    while (!ADCIntStatus(ui32Base, 0, false)) {
        /* 等待中断状态置位 */
    }

    /* 读取采样结果 */
    ADCSequenceDataGet(ui32Base, 0, raw);

    return 0;
}

int zc_adc_sample_mv(uint8_t id, uint8_t channel, uint32_t *mv)
{
    if (id < 1 || id > ADC_INST_MAX || !mv) return -1;

    uint32_t raw = 0;
    if (zc_adc_sample(id, channel, &raw) != 0) return -1;

    /* TM4C12x ADC 为 12-bit: 0~4095 → 0~vref_mv */
    *mv = (raw * s_vref_mv[id - 1]) / 4095;
    return 0;
}

#endif /* BSP_USING_ADC */
