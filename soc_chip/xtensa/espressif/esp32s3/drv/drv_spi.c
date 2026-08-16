#include "esp32s3_regs.h"
#include "zc_spi_api.h"
#include <stdint.h>
#include <stddef.h>

int zc_spi_init(const zc_spi_cfg_t *cfg)
{
    if (!cfg) return -1;
    uint32_t id = cfg->id;
    if (id < 2 || id > 3) return -1;
    uint32_t freq = cfg->max_hz ? cfg->max_hz : 1000000;
    uint32_t div = APB_CLK_FREQ / freq;
    if (div < 2) div = 2;
    uint32_t n = div - 1;
    uint32_t h = (n > 1) ? (n / 2 - 1) : 0;
    uint32_t l = n;

    REG_WRITE(SPI_CLOCK_REG(id), ((n & 0x3F) << 12) | ((h & 0x3F) << 6) | (l & 0x3F));
    REG_WRITE(SPI_USER_REG(id), SPI_USR_MOSI | SPI_USR_MISO);
    REG_WRITE(SPI_CMD_REG(id), 0);
    return 0;
}

int zc_spi_deinit(uint8_t id) { (void)id; return 0; }

int zc_spi_transfer(uint8_t id, const uint8_t *tx, uint8_t *rx, uint16_t len, uint32_t timeout_ms)
{
    (void)timeout_ms;
    if (id < 2 || id > 3) return -1;
    for (uint16_t i = 0; i < len; i++) {
        REG_WRITE(SPI_W0_REG(id), tx ? tx[i] : 0);
        REG_WRITE(SPI_MOSI_DLEN_REG(id), 7);
        if (rx) REG_WRITE(SPI_MISO_DLEN_REG(id), 7);
        REG_WRITE(SPI_CMD_REG(id), SPI_UPDATE);
        while (REG_READ(SPI_CMD_REG(id)) & SPI_UPDATE);
        REG_WRITE(SPI_CMD_REG(id), SPI_USR);
        while (REG_READ(SPI_CMD_REG(id)) & SPI_USR);
        if (rx) rx[i] = REG_READ(SPI_W0_REG(id)) & 0xFF;
    }
    return (int)len;
}

int zc_spi_send(uint8_t id, const uint8_t *tx, uint16_t len, uint32_t timeout_ms)
{ return zc_spi_transfer(id, tx, NULL, len, timeout_ms); }

int zc_spi_recv(uint8_t id, uint8_t *rx, uint16_t len, uint32_t timeout_ms)
{ return zc_spi_transfer(id, NULL, rx, len, timeout_ms); }