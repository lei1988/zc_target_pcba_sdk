#include "zc_adc_api.h"
#include "stm32f2xx_hal.h"
#include <string.h>

#ifdef BSP_USING_ADC

#define ADC_INST_MAX  3

static ADC_HandleTypeDef s_hadc[ADC_INST_MAX];
static uint32_t          s_vref_mv[ADC_INST_MAX];

static ADC_TypeDef * const s_inst_map[] = { ADC1, ADC2, ADC3 };

static void adc_clk_enable(uint8_t id)
{
    switch (id) {
    case 1: __HAL_RCC_ADC1_CLK_ENABLE(); break;
    case 2: __HAL_RCC_ADC2_CLK_ENABLE(); break;
    case 3: __HAL_RCC_ADC3_CLK_ENABLE(); break;
    default: break;
    }
}

static const uint32_t s_sampletime_map[] = {
    ADC_SAMPLETIME_3CYCLES,
    ADC_SAMPLETIME_15CYCLES,
    ADC_SAMPLETIME_28CYCLES,
    ADC_SAMPLETIME_56CYCLES,
    ADC_SAMPLETIME_84CYCLES,
    ADC_SAMPLETIME_112CYCLES,
    ADC_SAMPLETIME_144CYCLES,
    ADC_SAMPLETIME_480CYCLES,
};

int zc_adc_init(const zc_adc_cfg_t *cfg)
{
    if (!cfg || cfg->id < 1 || cfg->id > ADC_INST_MAX) return -1;

    adc_clk_enable(cfg->id);
    s_vref_mv[cfg->id - 1] = cfg->vref_mv ? cfg->vref_mv : 3300;

    ADC_HandleTypeDef *h = &s_hadc[cfg->id - 1];
    memset(h, 0, sizeof(*h));

    h->Instance                   = s_inst_map[cfg->id - 1];
    h->Init.ClockPrescaler        = ADC_CLOCK_SYNC_PCLK_DIV4;
    h->Init.Resolution            = ADC_RESOLUTION_12B;
    h->Init.ScanConvMode          = DISABLE;
    h->Init.ContinuousConvMode    = DISABLE;
    h->Init.DiscontinuousConvMode = DISABLE;
    h->Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;
    h->Init.ExternalTrigConv      = ADC_SOFTWARE_START;
    h->Init.DataAlign             = ADC_DATAALIGN_RIGHT;
    h->Init.NbrOfConversion       = 1;
    h->Init.DMAContinuousRequests = DISABLE;
    h->Init.EOCSelection          = ADC_EOC_SINGLE_CONV;

    return (HAL_ADC_Init(h) == HAL_OK) ? 0 : -1;
}

int zc_adc_deinit(uint8_t id)
{
    if (id < 1 || id > ADC_INST_MAX) return -1;
    HAL_ADC_DeInit(&s_hadc[id - 1]);
    return 0;
}

int zc_adc_sample(uint8_t id, uint8_t channel, uint32_t *raw)
{
    if (id < 1 || id > ADC_INST_MAX || !raw) return -1;

    ADC_HandleTypeDef *h = &s_hadc[id - 1];

    ADC_ChannelConfTypeDef ch_cfg = {0};
    ch_cfg.Channel      = channel;
    ch_cfg.Rank         = 1;
    ch_cfg.SamplingTime = ADC_SAMPLETIME_56CYCLES;
    if (HAL_ADC_ConfigChannel(h, &ch_cfg) != HAL_OK) return -1;

    HAL_ADC_Start(h);
    if (HAL_ADC_PollForConversion(h, 10) != HAL_OK) return -1;
    *raw = HAL_ADC_GetValue(h);
    HAL_ADC_Stop(h);
    return 0;
}

int zc_adc_sample_mv(uint8_t id, uint8_t channel, uint32_t *mv)
{
    if (id < 1 || id > ADC_INST_MAX || !mv) return -1;
    uint32_t raw = 0;
    if (zc_adc_sample(id, channel, &raw) != 0) return -1;
    /* 12-bit ADC: 0~4095 → 0~vref_mv */
    *mv = (raw * s_vref_mv[id - 1]) / 4095;
    return 0;
}

#endif /* BSP_USING_ADC */
