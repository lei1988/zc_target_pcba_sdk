#ifndef __ZC_SPI_API_H
#define __ZC_SPI_API_H

#include <stdint.h>

typedef enum {
    ZC_SPI_MODE_0 = 0,   /* CPOL=0, CPHA=0 */
    ZC_SPI_MODE_1 = 1,   /* CPOL=0, CPHA=1 */
    ZC_SPI_MODE_2 = 2,   /* CPOL=1, CPHA=0 */
    ZC_SPI_MODE_3 = 3,   /* CPOL=1, CPHA=1 */
} zc_spi_mode_t;

typedef enum {
    ZC_SPI_DATASIZE_8  = 0,
    ZC_SPI_DATASIZE_16 = 1,
} zc_spi_datasize_t;

typedef enum {
    ZC_SPI_FIRSTBIT_MSB = 0,
    ZC_SPI_FIRSTBIT_LSB = 1,
} zc_spi_firstbit_t;

typedef struct {
    uint8_t            id;          /* SPI 实例编号，从 1 开始（SPI1=1...）*/
    uint32_t           max_hz;      /* 最大时钟频率（Hz）*/
    zc_spi_mode_t      mode;
    zc_spi_datasize_t  datasize;
    zc_spi_firstbit_t  firstbit;
} zc_spi_cfg_t;

/* 由各芯片 drv/drv_spi.c 实现 */
int zc_spi_init(const zc_spi_cfg_t *cfg);
int zc_spi_deinit(uint8_t id);
int zc_spi_transfer(uint8_t id, const uint8_t *tx, uint8_t *rx, uint16_t len, uint32_t timeout_ms);
int zc_spi_send(uint8_t id, const uint8_t *tx, uint16_t len, uint32_t timeout_ms);
int zc_spi_recv(uint8_t id, uint8_t *rx, uint16_t len, uint32_t timeout_ms);

#endif /* __ZC_SPI_API_H */
