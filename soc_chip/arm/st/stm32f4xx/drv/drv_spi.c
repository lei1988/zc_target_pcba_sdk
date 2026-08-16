#include "zc_spi_api.h"
#include "stm32f4xx_hal.h"
#include <string.h>

#ifdef BSP_USING_SPI

#define SPI_INST_MAX  3

static SPI_HandleTypeDef s_hspi[SPI_INST_MAX];

static SPI_TypeDef * const s_inst_map[] = { SPI1, SPI2, SPI3 };

static void spi_clk_enable(uint8_t id)
{
    switch (id) {
    case 1: __HAL_RCC_SPI1_CLK_ENABLE(); break;
    case 2: __HAL_RCC_SPI2_CLK_ENABLE(); break;
    case 3: __HAL_RCC_SPI3_CLK_ENABLE(); break;
    default: break;
    }
}

/* 根据期望频率计算最接近的预分频系数（APB2 时钟 = 84 MHz for STM32F4 @168MHz）*/
static uint32_t calc_prescaler(uint32_t max_hz)
{
    /* APB2=84MHz for SPI1/4/5/6, APB1=42MHz for SPI2/3 */
    uint32_t pclk = (SPI1 == SPI1) ? 84000000UL : 42000000UL; /* 简化：按 APB2 */
    uint32_t div = pclk / max_hz;
    if (div <= 2)   return SPI_BAUDRATEPRESCALER_2;
    if (div <= 4)   return SPI_BAUDRATEPRESCALER_4;
    if (div <= 8)   return SPI_BAUDRATEPRESCALER_8;
    if (div <= 16)  return SPI_BAUDRATEPRESCALER_16;
    if (div <= 32)  return SPI_BAUDRATEPRESCALER_32;
    if (div <= 64)  return SPI_BAUDRATEPRESCALER_64;
    if (div <= 128) return SPI_BAUDRATEPRESCALER_128;
    return SPI_BAUDRATEPRESCALER_256;
}

static const uint32_t s_cpol_map[] = { SPI_POLARITY_LOW, SPI_POLARITY_LOW,
                                        SPI_POLARITY_HIGH, SPI_POLARITY_HIGH };
static const uint32_t s_cpha_map[] = { SPI_PHASE_1EDGE, SPI_PHASE_2EDGE,
                                        SPI_PHASE_1EDGE, SPI_PHASE_2EDGE };

int zc_spi_init(const zc_spi_cfg_t *cfg)
{
    if (!cfg || cfg->id < 1 || cfg->id > SPI_INST_MAX) return -1;

    spi_clk_enable(cfg->id);

    SPI_HandleTypeDef *h = &s_hspi[cfg->id - 1];
    memset(h, 0, sizeof(*h));

    h->Instance               = s_inst_map[cfg->id - 1];
    h->Init.Mode              = SPI_MODE_MASTER;
    h->Init.Direction         = SPI_DIRECTION_2LINES;
    h->Init.DataSize          = (cfg->datasize == ZC_SPI_DATASIZE_16)
                                  ? SPI_DATASIZE_16BIT : SPI_DATASIZE_8BIT;
    h->Init.CLKPolarity       = s_cpol_map[cfg->mode];
    h->Init.CLKPhase          = s_cpha_map[cfg->mode];
    h->Init.NSS               = SPI_NSS_SOFT;
    h->Init.BaudRatePrescaler = calc_prescaler(cfg->max_hz);
    h->Init.FirstBit          = (cfg->firstbit == ZC_SPI_FIRSTBIT_LSB)
                                  ? SPI_FIRSTBIT_LSB : SPI_FIRSTBIT_MSB;
    h->Init.TIMode            = SPI_TIMODE_DISABLE;
    h->Init.CRCCalculation    = SPI_CRCCALCULATION_DISABLE;
    h->Init.CRCPolynomial     = 10;

    return (HAL_SPI_Init(h) == HAL_OK) ? 0 : -1;
}

int zc_spi_deinit(uint8_t id)
{
    if (id < 1 || id > SPI_INST_MAX) return -1;
    HAL_SPI_DeInit(&s_hspi[id - 1]);
    return 0;
}

int zc_spi_transfer(uint8_t id, const uint8_t *tx, uint8_t *rx, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > SPI_INST_MAX) return -1;
    HAL_StatusTypeDef st = HAL_SPI_TransmitReceive(&s_hspi[id - 1],
                                                    (uint8_t *)tx, rx, len, timeout_ms);
    return (st == HAL_OK) ? 0 : -1;
}

int zc_spi_send(uint8_t id, const uint8_t *tx, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > SPI_INST_MAX) return -1;
    return (HAL_SPI_Transmit(&s_hspi[id - 1], (uint8_t *)tx, len, timeout_ms) == HAL_OK) ? 0 : -1;
}

int zc_spi_recv(uint8_t id, uint8_t *rx, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > SPI_INST_MAX) return -1;
    return (HAL_SPI_Receive(&s_hspi[id - 1], rx, len, timeout_ms) == HAL_OK) ? 0 : -1;
}

#endif /* BSP_USING_SPI */
