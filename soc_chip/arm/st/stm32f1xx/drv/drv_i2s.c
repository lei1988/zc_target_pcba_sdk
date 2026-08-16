#include "zc_i2s_api.h"
#include "stm32f1xx_hal.h"
#include <string.h>

#ifdef BSP_USING_I2S

/* STM32F4 上 SPI2/SPI3 支持 I2S 模式 */
#define I2S_INST_MAX  2

static I2S_HandleTypeDef s_hi2s[I2S_INST_MAX];

static SPI_TypeDef * const s_inst_map[] = { SPI2, SPI3 };   /* index 0→SPI2, 1→SPI3 */

static void i2s_clk_enable(uint8_t idx)
{
    if (idx == 0) { __HAL_RCC_SPI2_CLK_ENABLE(); }
    else          { __HAL_RCC_SPI3_CLK_ENABLE(); }
}

/* 外设 id 映射：SPI2=2→idx=0, SPI3=3→idx=1 */
static int id_to_idx(uint8_t id)
{
    if (id == 2) return 0;
    if (id == 3) return 1;
    return -1;
}

static const uint32_t s_std_map[] = {
    I2S_STANDARD_PHILIPS,
    I2S_STANDARD_MSB,
    I2S_STANDARD_LSB,
    I2S_STANDARD_PCM_SHORT,
    I2S_STANDARD_PCM_LONG,
};

static const uint32_t s_fmt_map[] = {
    I2S_DATAFORMAT_16B,
    I2S_DATAFORMAT_16B_EXTENDED,
    I2S_DATAFORMAT_24B,
    I2S_DATAFORMAT_32B,
};

static const uint32_t s_mode_map[] = {
    I2S_MODE_MASTER_TX,
    I2S_MODE_MASTER_RX,
    I2S_MODE_SLAVE_TX,
    I2S_MODE_SLAVE_RX,
};

/* STM32F4 HAL 音频频率映射 */
static uint32_t freq_to_hal(uint32_t hz)
{
    switch (hz) {
    case  8000: return I2S_AUDIOFREQ_8K;
    case 11025: return I2S_AUDIOFREQ_11K;
    case 16000: return I2S_AUDIOFREQ_16K;
    case 22050: return I2S_AUDIOFREQ_22K;
    case 32000: return I2S_AUDIOFREQ_32K;
    case 44100: return I2S_AUDIOFREQ_44K;
    case 48000: return I2S_AUDIOFREQ_48K;
    case 96000: return I2S_AUDIOFREQ_96K;
    default:    return I2S_AUDIOFREQ_44K;
    }
}

int zc_i2s_init(const zc_i2s_cfg_t *cfg)
{
    if (!cfg) return -1;
    int idx = id_to_idx(cfg->id);
    if (idx < 0) return -1;

    i2s_clk_enable((uint8_t)idx);

    I2S_HandleTypeDef *h = &s_hi2s[idx];
    memset(h, 0, sizeof(*h));
    h->Instance            = s_inst_map[idx];
    h->Init.Mode           = s_mode_map[cfg->mode];
    h->Init.Standard       = s_std_map[cfg->standard];
    h->Init.DataFormat     = s_fmt_map[cfg->dataformat];
    h->Init.MCLKOutput     = I2S_MCLKOUTPUT_ENABLE;
    h->Init.AudioFreq      = freq_to_hal(cfg->audio_freq);
    h->Init.CPOL           = I2S_CPOL_LOW;
    h->Init.ClockSource    = I2S_CLOCK_SYSCLK;
    h->Init.FullDuplexMode = I2S_FULLDUPLEXMODE_DISABLE;

    return (HAL_I2S_Init(h) == HAL_OK) ? 0 : -1;
}

int zc_i2s_deinit(uint8_t id)
{
    int idx = id_to_idx(id);
    if (idx < 0) return -1;
    HAL_I2S_DeInit(&s_hi2s[idx]);
    return 0;
}

int zc_i2s_send(uint8_t id, const uint16_t *data, uint16_t size, uint32_t timeout_ms)
{
    int idx = id_to_idx(id);
    if (idx < 0 || !data) return -1;
    return (HAL_I2S_Transmit(&s_hi2s[idx], (uint16_t *)data, size, timeout_ms) == HAL_OK) ? 0 : -1;
}

int zc_i2s_recv(uint8_t id, uint16_t *data, uint16_t size, uint32_t timeout_ms)
{
    int idx = id_to_idx(id);
    if (idx < 0 || !data) return -1;
    return (HAL_I2S_Receive(&s_hi2s[idx], data, size, timeout_ms) == HAL_OK) ? 0 : -1;
}

#endif /* BSP_USING_I2S */
