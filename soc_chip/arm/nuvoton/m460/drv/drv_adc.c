#include "zc_adc_api.h"
#include "m460.h"
#include "eadc.h"
#include <string.h>

#ifdef BSP_USING_ADC

#define ADC_INST_MAX  2   /* EADC0/EADC1 */

static EADC_T * const s_inst_map[] = { EADC0, EADC1 };
static uint32_t s_vref_mv[ADC_INST_MAX];

static void adc_clk_enable(uint8_t id)
{
    switch (id)
    {
    case 1: CLK_EnableModuleClock(EADC0_MODULE); break;
    case 2: CLK_EnableModuleClock(EADC1_MODULE); break;
    default: break;
    }
}

int zc_adc_init(const zc_adc_cfg_t *cfg)
{
    if (!cfg || cfg->id < 1 || cfg->id > ADC_INST_MAX) return -1;

    adc_clk_enable(cfg->id);
    s_vref_mv[cfg->id - 1] = cfg->vref_mv ? cfg->vref_mv : 3300;

    /* 单端输入模式 */
    EADC_Open(s_inst_map[cfg->id - 1], 0u);
    return 0;
}

int zc_adc_deinit(uint8_t id)
{
    if (id < 1 || id > ADC_INST_MAX) return -1;
    EADC_Close(s_inst_map[id - 1]);
    return 0;
}

int zc_adc_sample(uint8_t id, uint8_t channel, uint32_t *raw)
{
    EADC_T *eadc;

    if (id < 1 || id > ADC_INST_MAX || !raw) return -1;

    eadc = s_inst_map[id - 1];

    /* 采样模块 0，软件触发，指定通道 */
    EADC_ConfigSampleModule(eadc, 0u, EADC_SOFTWARE_TRIGGER, channel);
    EADC_START_CONV(eadc, 1u << 0);

    /* 等待数据有效 */
    while (!EADC_GET_DATA_VALID_FLAG(eadc, 1u << 0))
    {
    }

    *raw = EADC_GET_CONV_DATA(eadc, 0u);
    return 0;
}

int zc_adc_sample_mv(uint8_t id, uint8_t channel, uint32_t *mv)
{
    uint32_t raw = 0;

    if (!mv) return -1;
    if (zc_adc_sample(id, channel, &raw) != 0) return -1;

    /* M460 EADC 为 12-bit：0~4095 → 0~vref_mv */
    *mv = (raw * s_vref_mv[id - 1]) / 4095;
    return 0;
}

#endif /* BSP_USING_ADC */

