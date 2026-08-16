#include "zc_i2c_api.h"
#include "stm32f7xx_hal.h"
#include <string.h>

#ifdef BSP_USING_I2C

/* STM32F7 I2C Timing 值（PCLK1=54MHz @216MHz 系统时钟，来自 AN4235）*/
#define I2C_TIMING_100K   0x20404768UL
#define I2C_TIMING_400K   0x6000030DUL
#define I2C_TIMING_1M     0x00300617UL

#define I2C_INST_MAX  4

static I2C_HandleTypeDef s_hi2c[I2C_INST_MAX];
static I2C_TypeDef * const s_inst_map[] = { I2C1, I2C2, I2C3, I2C4 };
static const uint32_t s_timing_map[] = { I2C_TIMING_100K, I2C_TIMING_400K, I2C_TIMING_1M };

static void i2c_clk_enable(uint8_t id) {
    switch(id) {
    case 1: __HAL_RCC_I2C1_CLK_ENABLE(); break;
    case 2: __HAL_RCC_I2C2_CLK_ENABLE(); break;
    case 3: __HAL_RCC_I2C3_CLK_ENABLE(); break;
    case 4: __HAL_RCC_I2C4_CLK_ENABLE(); break;
    default: break;
    }
}

int zc_i2c_init(const zc_i2c_cfg_t *cfg) {
    if (!cfg || cfg->id < 1 || cfg->id > I2C_INST_MAX) return -1;
    i2c_clk_enable(cfg->id);
    I2C_HandleTypeDef *h = &s_hi2c[cfg->id - 1];
    memset(h, 0, sizeof(*h));
    h->Instance             = s_inst_map[cfg->id - 1];
    h->Init.Timing          = s_timing_map[cfg->speed];
    h->Init.OwnAddress1     = 0;
    h->Init.AddressingMode  = I2C_ADDRESSINGMODE_7BIT;
    h->Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    h->Init.OwnAddress2     = 0;
    h->Init.OwnAddress2Masks= I2C_OA2_NOMASK;
    h->Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    h->Init.NoStretchMode   = I2C_NOSTRETCH_DISABLE;
    return (HAL_I2C_Init(h) == HAL_OK) ? 0 : -1;
}

int zc_i2c_deinit(uint8_t id) {
    if (id < 1 || id > I2C_INST_MAX) return -1;
    HAL_I2C_DeInit(&s_hi2c[id-1]);
    return 0;
}

int zc_i2c_write_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                     const uint8_t *data, uint16_t len, uint32_t timeout_ms) {
    if (id < 1 || id > I2C_INST_MAX) return -1;
    return (HAL_I2C_Mem_Write(&s_hi2c[id-1], (uint16_t)(dev_addr<<1),
            reg_addr, I2C_MEMADD_SIZE_8BIT, (uint8_t*)data, len, timeout_ms) == HAL_OK) ? 0:-1;
}

int zc_i2c_read_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                    uint8_t *data, uint16_t len, uint32_t timeout_ms) {
    if (id < 1 || id > I2C_INST_MAX) return -1;
    return (HAL_I2C_Mem_Read(&s_hi2c[id-1], (uint16_t)(dev_addr<<1),
            reg_addr, I2C_MEMADD_SIZE_8BIT, data, len, timeout_ms) == HAL_OK) ? 0:-1;
}

int zc_i2c_probe(uint8_t id, uint8_t dev_addr, uint32_t timeout_ms) {
    if (id < 1 || id > I2C_INST_MAX) return -1;
    return (HAL_I2C_IsDeviceReady(&s_hi2c[id-1], (uint16_t)(dev_addr<<1), 3, timeout_ms) == HAL_OK) ? 0:-1;
}

#endif /* BSP_USING_I2C */
