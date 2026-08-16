#include "esp32c3_regs.h"
#include <stdint.h>
#include <stddef.h>

#define SPI_BASE DR_REG_SPI2_BASE

int zc_spi_init(uint32_t id, uint32_t mode, uint32_t freq)
{
    (void)id;
    /* ESP32-C3 APB clock is 80MHz */
    uint32_t clk_div = 80000000 / freq;
    if (clk_div < 2) clk_div = 2;
    REG_WRITE(SPI_BASE + SPI_CLOCK_REG, ((clk_div/2-1)<<12)|(clk_div/2-1));
    REG_WRITE(SPI_BASE + SPI_USER_REG, (1<<5)|(1<<3));
    return 0;
}

int zc_spi_deinit(uint32_t id) { (void)id; return 0; }

int zc_spi_transfer(uint32_t id, const uint8_t *tx, uint8_t *rx, uint32_t len)
{
    (void)id;
    for (uint32_t i = 0; i < len; i++) {
        REG_WRITE(SPI_BASE + SPI_W0_REG, tx ? tx[i] : 0);
        REG_WRITE(SPI_BASE + SPI_MOSI_DLEN_REG, 7);
        if (rx) REG_WRITE(SPI_BASE + SPI_MISO_DLEN_REG, 7);
        REG_WRITE(SPI_BASE + SPI_CMD_REG, 1);
        while (REG_READ(SPI_BASE + SPI_CMD_REG) & 1);
        if (rx) rx[i] = REG_READ(SPI_BASE + SPI_W0_REG) & 0xFF;
    }
    return len;
}

int zc_spi_send(uint32_t id, const uint8_t *data, uint32_t len)
{ return zc_spi_transfer(id, data, NULL, len); }

int zc_spi_recv(uint32_t id, uint8_t *data, uint32_t len)
{ return zc_spi_transfer(id, NULL, data, len); }
