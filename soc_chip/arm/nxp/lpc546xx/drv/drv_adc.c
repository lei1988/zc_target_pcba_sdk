#include "zc_adc_api.h"
#include "fsl_adc.h"
#include "fsl_clock.h"
#include "fsl_reset.h"
#include <string.h>

#ifdef BSP_USING_ADC

#define ADC_INST_MAX  1

static ADC_Type *s_adc_base[ADC_INST_MAX];
static uint32_t  s_vref_mv[ADC_INST_MAX];

static ADC_Type * const s_inst_map[] = {
    ADC0
};

static void adc_clk_enable(uint8_t id)
{
    switch (id) {
    case 1: CLOCK_EnableClock(kCLOCK_Adc0); break;
    default: break;
    }
}

int zc_adc_init(const zc_adc_cfg_t *cfg)
{
    if (!cfg || cfg->id < 1 || cfg->id > ADC_INST_MAX) return -1;

    adc_clk_enable(cfg->id);
    s_vref_mv[cfg->id - 1] = cfg->vref_mv ? cfg->vref_mv : 3300;

    uint8_t idx = cfg->id - 1;
    s_adc_base[idx] = s_inst_map[idx];

    adc_config_t adc_cfg;
    ADC_GetDefaultConfig(&adc_cfg);

    adc_cfg.clockDividerNumber = 4;
    adc_cfg.enableLowPowerMode = false;
    adc_cfg.enableAnalogPGA    = false;
    adc_cfg.sampleRateMode     = kADC_SampleRateHigh;

    status_t st = ADC_Init(s_adc_base[idx], &adc_cfg);
    return (st == kStatus_Success) ? 0 : -1;
}

int zc_adc_deinit(uint8_t id)
{
    if (id < 1 || id > ADC_INST_MAX) return -1;
    ADC_Deinit(s_adc_base[id - 1]);
    return 0;
}

int zc_adc_sample(uint8_t id, uint8_t channel, uint32_t *raw)
{
    if (id < 1 || id > ADC_INST_MAX || !raw) return -1;

    uint8_t idx = id - 1;

    adc_channel_config_t ch_cfg;
    ch_cfg.channelNumber = channel;
    ch_cfg.enableInterruptOnConversionCompleted = false;

    ADC_SetChannelConfig(s_adc_base[idx], kADC_Group0, &ch_cfg);

    ADC_DoSoftwareTrigger(s_adc_base[idx], kADC_Group0);

    while (!ADC_GetChannelConversionResult(s_adc_base[idx], kADC_Group0, NULL))
    {
    }

    adc_result_info_t result;
    if (ADC_GetChannelConversionResult(s_adc_base[idx], kADC_Group0, &result) != kStatus_Success)
    {
        return -1;
    }

    *raw = result.result;
    return 0;
}

int zc_adc_sample_mv(uint8_t id, uint8_t channel, uint32_t *mv)
{
    if (id < 1 || id > ADC_INST_MAX || !mv) return -1;

    uint32_t raw = 0;
    if (zc_adc_sample(id, channel, &raw) != 0) return -1;

    *mv = (raw * s_vref_mv[id - 1]) / 4095;
    return 0;
}

#endif /* BSP_USING_ADC */
