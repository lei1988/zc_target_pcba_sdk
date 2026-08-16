/**
 * @file    drv_spi.c
 * @brief   SPI 外设驱动（GD32VF10x, RISC-V）
 */

#include "gd32vf103.h"
#include "zc_spi_api.h"
#include <string.h>

#ifdef BSP_USING_SPI

#define SPI_INST_MAX  3

static uint32_t const s_inst_map[] = {
    SPI0, SPI1, SPI2,
};

static void spi_clk_enable_static(uint8_t id)
{
    switch (id) {
    case 1: rcu_periph_clock_enable(RCU_SPI0); break;
    case 2: rcu_periph_clock_enable(RCU_SPI1); break;
    case 3: rcu_periph_clock_enable(RCU_SPI2); break;
    default: break;
    }
}

static const uint32_t s_mode_map[] = {
    SPI_CK_PL_LOW_PH_1EDGE,
    SPI_CK_PL_LOW_PH_2EDGE,
    SPI_CK_PL_HIGH_PH_1EDGE,
    SPI_CK_PL_HIGH_PH_2EDGE,
};
static const uint32_t s_datasize_map[] = {
    SPI_FRAMESIZE_8BIT, SPI_FRAMESIZE_16BIT,
};
static const uint32_t s_firstbit_map[] = {
    SPI_ENDIAN_MSB, SPI_ENDIAN_LSB,
};

int zc_spi_init(const zc_spi_cfg_t *cfg)
{
    if ((cfg == NULL) || (cfg->id < 1) || (cfg->id > SPI_INST_MAX)) return -1;
    spi_clk_enable_static(cfg->id);
    uint32_t spi_periph = s_inst_map[cfg->id - 1];
    spi_i2s_deinit(spi_periph);
    spi_parameter_struct spi_cfg;
    memset(&spi_cfg, 0, sizeof(spi_cfg));
    spi_cfg.device_mode          = SPI_MASTER;
    spi_cfg.trans_mode           = SPI_TRANSMODE_FULLDUPLEX;
    spi_cfg.frame_size           = s_datasize_map[cfg->datasize];
    spi_cfg.clock_polarity_phase = s_mode_map[cfg->mode];
    spi_cfg.nss                  = SPI_NSS_SOFT;
    spi_cfg.prescale             = SPI_PSC_2;
    spi_cfg.endian               = s_firstbit_map[cfg->firstbit];
    spi_init(spi_periph, &spi_cfg);
    spi_enable(spi_periph);
    return 0;
}

int zc_spi_deinit(uint8_t id)
{
    if ((id < 1) || (id > SPI_INST_MAX)) return -1;
    spi_i2s_deinit(s_inst_map[id - 1]);
    return 0;
}

int zc_spi_transfer(uint8_t id, const uint8_t *tx, uint8_t *rx,
                    uint16_t len, uint32_t timeout_ms)
{
    if ((id < 1) || (id > SPI_INST_MAX) || (len == 0)) return -1;
    uint32_t spi_periph = s_inst_map[id - 1];
    uint32_t timeout_ticks = timeout_ms * 1000U;
    for (uint16_t i = 0; i < len; i++) {
        uint8_t tx_byte = (tx != NULL) ? tx[i] : 0xFF;
        uint32_t wait = timeout_ticks;
        while ((spi_i2s_flag_get(spi_periph, SPI_FLAG_TBE) == RESET) && (wait > 0)) wait--;
        if (wait == 0) return -1;
        spi_i2s_data_transmit(spi_periph, tx_byte);
        wait = timeout_ticks;
        while ((spi_i2s_flag_get(spi_periph, SPI_FLAG_RBNE) == RESET) && (wait > 0)) wait--;
        if (wait == 0) return -1;
        uint8_t rx_byte = (uint8_t)spi_i2s_data_receive(spi_periph);
        if (rx != NULL) rx[i] = rx_byte;
    }
    return 0;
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
