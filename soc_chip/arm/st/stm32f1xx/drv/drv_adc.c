#include "zc_adc_api.h"
#include "stm32f1xx_hal.h"
#include <string.h>

#ifdef BSP_USING_ADC

#define ADC_INST_MAX  2
static ADC_HandleTypeDef s_hadc[ADC_INST_MAX];
static uint32_t          s_vref_mv[ADC_INST_MAX];
static ADC_TypeDef * const s_inst_map[] = { ADC1, ADC2 };

static void adc_clk_enable(uint8_t id) {
    switch(id) {
    case 1: __HAL_RCC_ADC1_CLK_ENABLE(); break;
    case 2: __HAL_RCC_ADC2_CLK_ENABLE(); break;
    default: break;
    }
}

/* F1 ADC SampleTime 枚举与 F4 相同 */
int zc_adc_init(const zc_adc_cfg_t *cfg) {
    if (!cfg || cfg->id<1 || cfg->id>ADC_INST_MAX) return -1;
    adc_clk_enable(cfg->id);
    s_vref_mv[cfg->id-1] = cfg->vref_mv ? cfg->vref_mv : 3300;
    ADC_HandleTypeDef *h = &s_hadc[cfg->id-1];
    memset(h, 0, sizeof(*h));
    h->Instance                   = s_inst_map[cfg->id-1];
    h->Init.ScanConvMode          = ADC_SCAN_DISABLE;
    h->Init.ContinuousConvMode    = DISABLE;
    h->Init.DiscontinuousConvMode = DISABLE;
    h->Init.ExternalTrigConv      = ADC_SOFTWARE_START;
    h->Init.DataAlign             = ADC_DATAALIGN_RIGHT;
    h->Init.NbrOfConversion       = 1;
    return (HAL_ADC_Init(h) == HAL_OK) ? 0 : -1;
}

int zc_adc_deinit(uint8_t id) {
    if (id<1||id>ADC_INST_MAX) return -1;
    HAL_ADC_DeInit(&s_hadc[id-1]); return 0;
}

int zc_adc_sample(uint8_t id, uint8_t channel, uint32_t *raw) {
    if (id<1||id>ADC_INST_MAX||!raw) return -1;
    ADC_ChannelConfTypeDef ch = {0};
    ch.Channel      = channel;
    ch.Rank         = ADC_REGULAR_RANK_1;
    ch.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
    if (HAL_ADC_ConfigChannel(&s_hadc[id-1], &ch) != HAL_OK) return -1;
    HAL_ADC_Start(&s_hadc[id-1]);
    if (HAL_ADC_PollForConversion(&s_hadc[id-1], 10) != HAL_OK) return -1;
    *raw = HAL_ADC_GetValue(&s_hadc[id-1]);
    HAL_ADC_Stop(&s_hadc[id-1]);
    return 0;
}

int zc_adc_sample_mv(uint8_t id, uint8_t channel, uint32_t *mv) {
    if (!mv) return -1;
    uint32_t raw=0;
    if (zc_adc_sample(id,channel,&raw)!=0) return -1;
    *mv = (raw * s_vref_mv[id-1]) / 4095;
    return 0;
}

#endif /* BSP_USING_ADC */
