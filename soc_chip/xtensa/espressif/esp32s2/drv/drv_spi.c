#include "esp32s2_regs.h"
#include <stdint.h>
#include <stddef.h>

int zc_spi_init(uint32_t id, uint32_t mode, uint32_t freq)
{
    if (id < 2 || id > 3) return -1;
    (void)mode;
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

int zc_spi_deinit(uint32_t id) { (void)id; return 0; }

int zc_spi_transfer(uint32_t id, const uint8_t *tx, uint8_t *rx, uint32_t len)
{
    if (id < 2 || id > 3) return -1;
    for (uint32_t i = 0; i < len; i++) {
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

int zc_spi_send(uint32_t id, const uint8_t *data, uint32_t len)
{ return zc_spi_transfer(id, data, NULL, len); }

int zc_spi_recv(uint32_t id, uint8_t *data, uint32_t len)
{ return zc_spi_transfer(id, NULL, data, len); }