#include "zc_spi_api.h"
#include "m460.h"
#include <string.h>

#ifdef BSP_USING_SPI

#define SPI_INST_MAX  4

static SPI_T * const s_inst_map[] =
{
    SPI0, SPI1, SPI2, SPI3
};

static void spi_clk_enable(uint8_t id)
{
    switch (id)
    {
    case 1: CLK_EnableModuleClock(SPI0_MODULE); break;
    case 2: CLK_EnableModuleClock(SPI1_MODULE); break;
    case 3: CLK_EnableModuleClock(SPI2_MODULE); break;
    case 4: CLK_EnableModuleClock(SPI3_MODULE); break;
    default: break;
    }
}

/* ZC SPI 模式 → Nuvoton SPI 格式 */
static uint32_t spi_mode_to_format(zc_spi_mode_t mode)
{
    switch (mode)
    {
    case ZC_SPI_MODE_0: return SPI_MODE_0;  /* CPOL=0, CPHA=0 */
    case ZC_SPI_MODE_1: return SPI_MODE_1;  /* CPOL=0, CPHA=1 */
    case ZC_SPI_MODE_2: return SPI_MODE_2;  /* CPOL=1, CPHA=0 */
    case ZC_SPI_MODE_3: return SPI_MODE_3;  /* CPOL=1, CPHA=1 */
    default:            return SPI_MODE_0;
    }
}

/* 根据期望频率计算预分频值 */
static uint32_t calc_divider(uint32_t max_hz)
{
    /* M460 SPI 时钟源通常为 PLL 或 HXT，假设 SPI 时钟 = 96 MHz */
    uint32_t spi_clk = 96000000UL;
    uint32_t div = 2;

    while (div <= 256)
    {
        if (spi_clk / div <= max_hz)
        {
            return div;
        }
        div *= 2;
    }

    return 256;
}

int zc_spi_init(const zc_spi_cfg_t *cfg)
{
    if (!cfg || cfg->id < 1 || cfg->id > SPI_INST_MAX) return -1;

    spi_clk_enable(cfg->id);

    SPI_T *spi = s_inst_map[cfg->id - 1];

    /* 计算预分频 */
    uint32_t divider = calc_divider(cfg->max_hz);

    /* 数据宽度 */
    uint32_t data_width = (cfg->datasize == ZC_SPI_DATASIZE_16) ? 16 : 8;

    /* SPI 模式 */
    uint32_t spi_mode = spi_mode_to_format(cfg->mode);

    /* 字节顺序 */
    uint32_t first_bit = (cfg->firstbit == ZC_SPI_FIRSTBIT_LSB) ?
                          SPI_FIRST_BIT_LSB : SPI_FIRST_BIT_MSB;

    /* 打开 SPI，主模式 */
    SPI_Open(spi, SPI_MASTER, spi_mode, data_width, divider);

    /* 设置字节顺序 */
    SPI_SetBusClock(spi, cfg->max_hz);

    return 0;
}

int zc_spi_deinit(uint8_t id)
{
    if (id < 1 || id > SPI_INST_MAX) return -1;

    SPI_Close(s_inst_map[id - 1]);

    return 0;
}

int zc_spi_transfer(uint8_t id, const uint8_t *tx, uint8_t *rx, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > SPI_INST_MAX) return -1;

    SPI_T *spi = s_inst_map[id - 1];
    uint32_t ret;

    if (tx != NULL && rx != NULL)
    {
        /* 全双工传输 */
        ret = SPI_MasterWriteRead(spi, (uint8_t *)tx, rx, len, timeout_ms);
    }
    else if (tx != NULL)
    {
        /* 只发送 */
        ret = SPI_MasterWriteRead(spi, (uint8_t *)tx, NULL, len, timeout_ms);
    }
    else if (rx != NULL)
    {
        /* 只接收：发送 0xFF 以产生时钟 */
        uint8_t dummy[256];
        uint16_t i;
        uint16_t chunk_len = (len < sizeof(dummy)) ? len : sizeof(dummy);

        for (i = 0; i < chunk_len; i++)
        {
            dummy[i] = 0xFF;
        }

        ret = SPI_MasterWriteRead(spi, dummy, rx, len, timeout_ms);
    }
    else
    {
        return -1;
    }

    return (ret == 0) ? 0 : -1;
}

int zc_spi_send(uint8_t id, const uint8_t *tx, uint16_t len, uint32_t timeout_ms)
{
    return zc_spi_transfer(id, tx, NULL, len, timeout_ms);
}

int zc_spi_recv(uint8_t id, uint8_t *rx, uint16_t len, uint32_t timeout_ms)
{
    return zc_spi_transfer(id, NULL, rx, len, timeout_ms);
}

#endif /* BSP_USING_SPI */
