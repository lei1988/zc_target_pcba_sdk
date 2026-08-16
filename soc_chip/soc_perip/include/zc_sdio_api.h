#ifndef __ZC_SDIO_API_H
#define __ZC_SDIO_API_H

#include <stdint.h>

typedef enum {
    ZC_SDIO_BUS_WIDTH_1B = 0,
    ZC_SDIO_BUS_WIDTH_4B = 1,
    ZC_SDIO_BUS_WIDTH_8B = 2,
} zc_sdio_bus_width_t;

typedef struct {
    uint8_t              id;          /* SDIO 实例，STM32F4 固定=1 */
    zc_sdio_bus_width_t  bus_width;
    uint32_t             clk_hz;      /* 总线时钟（Hz），初始化阶段 ≤400kHz，之后可提速 */
} zc_sdio_cfg_t;

/* SD 卡信息 */
typedef struct {
    uint32_t block_count;    /* 总块数 */
    uint32_t block_size;     /* 块大小（字节），通常 512 */
    uint64_t capacity_mb;    /* 容量（MB）*/
} zc_sdio_card_info_t;

/* 由各芯片 drv/drv_sdio.c 实现 */
int zc_sdio_init(const zc_sdio_cfg_t *cfg);
int zc_sdio_deinit(uint8_t id);
int zc_sdio_get_card_info(uint8_t id, zc_sdio_card_info_t *info);

/* 读写以 block_size 为单位（通常 512 字节）*/
int zc_sdio_read_blocks(uint8_t id, uint8_t *buf, uint32_t block_addr,
                        uint32_t block_cnt, uint32_t timeout_ms);
int zc_sdio_write_blocks(uint8_t id, const uint8_t *buf, uint32_t block_addr,
                         uint32_t block_cnt, uint32_t timeout_ms);
int zc_sdio_erase(uint8_t id, uint32_t start_addr, uint32_t end_addr, uint32_t timeout_ms);

#endif /* __ZC_SDIO_API_H */
