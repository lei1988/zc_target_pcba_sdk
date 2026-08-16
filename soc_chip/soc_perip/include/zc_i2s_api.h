#ifndef __ZC_I2S_API_H
#define __ZC_I2S_API_H

#include <stdint.h>

typedef enum {
    ZC_I2S_STD_PHILIPS    = 0,   /* I2S Philips 标准 */
    ZC_I2S_STD_MSB        = 1,   /* MSB 对齐 */
    ZC_I2S_STD_LSB        = 2,   /* LSB 对齐 */
    ZC_I2S_STD_PCM_SHORT  = 3,   /* PCM 短同步 */
    ZC_I2S_STD_PCM_LONG   = 4,   /* PCM 长同步 */
} zc_i2s_std_t;

typedef enum {
    ZC_I2S_DATAFORMAT_16B         = 0,
    ZC_I2S_DATAFORMAT_16B_EXT_32B = 1,
    ZC_I2S_DATAFORMAT_24B         = 2,
    ZC_I2S_DATAFORMAT_32B         = 3,
} zc_i2s_dataformat_t;

typedef enum {
    ZC_I2S_MODE_MASTER_TX = 0,
    ZC_I2S_MODE_MASTER_RX = 1,
    ZC_I2S_MODE_SLAVE_TX  = 2,
    ZC_I2S_MODE_SLAVE_RX  = 3,
} zc_i2s_mode_t;

typedef struct {
    uint8_t              id;          /* SPI/I2S 实例（SPI2=2, SPI3=3 支持 I2S）*/
    zc_i2s_mode_t        mode;
    zc_i2s_std_t         standard;
    zc_i2s_dataformat_t  dataformat;
    uint32_t             audio_freq;  /* 采样率（Hz），如 44100/48000 */
} zc_i2s_cfg_t;

/* 由各芯片 drv/drv_i2s.c 实现 */
int zc_i2s_init(const zc_i2s_cfg_t *cfg);
int zc_i2s_deinit(uint8_t id);
int zc_i2s_send(uint8_t id, const uint16_t *data, uint16_t size, uint32_t timeout_ms);
int zc_i2s_recv(uint8_t id, uint16_t *data, uint16_t size, uint32_t timeout_ms);

#endif /* __ZC_I2S_API_H */
