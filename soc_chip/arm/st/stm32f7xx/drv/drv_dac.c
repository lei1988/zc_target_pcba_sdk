#include "zc_dac_api.h"
#include "stm32f7xx_hal.h"
#include <string.h>

#ifdef BSP_USING_DAC

/* STM32F4 只有一个 DAC 外设（DAC1），含两个通道 */
static DAC_HandleTypeDef s_hdac;
static uint32_t          s_vref_mv[2];   /* [0]=ch1, [1]=ch2 */

static const uint32_t s_channel_map[] = { 0, DAC_CHANNEL_1, DAC_CHANNEL_2 };
static const uint32_t s_align_map[]   = {
    DAC_ALIGN_12B_R, DAC_ALIGN_12B_L, DAC_ALIGN_8B_R
};

int zc_dac_init(const zc_dac_cfg_t *cfg)
{
    if (!cfg || cfg->id != 1 || cfg->channel < 1 || cfg->channel > 2) return -1;

    __HAL_RCC_DAC_CLK_ENABLE();

    s_vref_mv[cfg->channel - 1] = cfg->vref_mv ? cfg->vref_mv : 3300;

    /* 首次调用时初始化 DAC 外设 */
    if (s_hdac.Instance == NULL) {
        memset(&s_hdac, 0, sizeof(s_hdac));
        s_hdac.Instance = DAC;
        if (HAL_DAC_Init(&s_hdac) != HAL_OK) return -1;
    }

    DAC_ChannelConfTypeDef ch_cfg = {0};
    ch_cfg.DAC_Trigger      = DAC_TRIGGER_NONE;
    ch_cfg.DAC_OutputBuffer = DAC_OUTPUTBUFFER_ENABLE;
    if (HAL_DAC_ConfigChannel(&s_hdac, &ch_cfg, s_channel_map[cfg->channel]) != HAL_OK)
        return -1;

    return (HAL_DAC_Start(&s_hdac, s_channel_map[cfg->channel]) == HAL_OK) ? 0 : -1;
}

int zc_dac_deinit(uint8_t id, uint8_t channel)
{
    if (id != 1 || channel < 1 || channel > 2) return -1;
    HAL_DAC_Stop(&s_hdac, s_channel_map[channel]);
    /* 若两路均停止则 DeInit */
    HAL_DAC_DeInit(&s_hdac);
    s_hdac.Instance = NULL;
    return 0;
}

int zc_dac_set_value(uint8_t id, uint8_t channel, uint32_t value)
{
    if (id != 1 || channel < 1 || channel > 2) return -1;
    return (HAL_DAC_SetValue(&s_hdac, s_channel_map[channel],
                              DAC_ALIGN_12B_R, value & 0xFFF) == HAL_OK) ? 0 : -1;
}

int zc_dac_set_mv(uint8_t id, uint8_t channel, uint32_t mv)
{
    if (id != 1 || channel < 1 || channel > 2) return -1;
    uint32_t vref = s_vref_mv[channel - 1];
    if (mv > vref) mv = vref;
    uint32_t value = (mv * 4095) / vref;
    return zc_dac_set_value(id, channel, value);
}

#endif /* BSP_USING_DAC */
