#include "zc_spi_api.h"
#if defined(BSP_USING_SPI) && (defined(SOC_ESP32) || defined(SOC_ESP32S2) || defined(SOC_ESP32S3))
#include "driver/spi_master.h"

static spi_device_handle_t s_spi = NULL;

int zc_spi_init(uint32_t id, uint32_t mode, uint32_t freq)
{
    spi_bus_config_t bus_cfg = {
        .mosi_io_num = 11, .miso_io_num = 13, .sclk_io_num = 12,
        .quadwp_io_num = -1, .quadhd_io_num = -1,
    };
    spi_device_interface_config_t dev_cfg = {0};
    dev_cfg.clock_speed_hz = freq;
    dev_cfg.mode = mode;
    dev_cfg.spics_io_num = 10;
    dev_cfg.queue_size = 1;
    spi_bus_initialize(SPI2_HOST, &bus_cfg, SPI_DMA_CH_AUTO);
    return spi_bus_add_device(SPI2_HOST, &dev_cfg, &s_spi);
}

int zc_spi_deinit(uint32_t id) { (void)id; return 0; }

int zc_spi_transfer(uint32_t id, const uint8_t *tx, uint8_t *rx, uint32_t len)
{
    spi_transaction_t t = {.length = len * 8, .tx_buffer = tx, .rx_buffer = rx};
    return spi_device_transmit(s_spi, &t);
}

int zc_spi_send(uint32_t id, const uint8_t *data, uint32_t len)
{
    return zc_spi_transfer(id, data, NULL, len);
}

int zc_spi_recv(uint32_t id, uint8_t *data, uint32_t len)
{
    return zc_spi_transfer(id, NULL, data, len);
}
#endif