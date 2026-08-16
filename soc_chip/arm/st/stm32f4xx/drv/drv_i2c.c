#include "zc_i2c_api.h"
#include "stm32f4xx_hal.h"
#include <string.h>

#ifdef BSP_USING_I2C

#define I2C_INST_MAX  3

static I2C_HandleTypeDef s_hi2c[I2C_INST_MAX];

static I2C_TypeDef * const s_inst_map[] = { I2C1, I2C2, I2C3 };

static void i2c_clk_enable(uint8_t id)
{
    switch (id) {
    case 1: __HAL_RCC_I2C1_CLK_ENABLE(); break;
    case 2: __HAL_RCC_I2C2_CLK_ENABLE(); break;
    case 3: __HAL_RCC_I2C3_CLK_ENABLE(); break;
    default: break;
    }
}

/* STM32F4 I2C 时钟速度（APB1 = 42 MHz） */
static const uint32_t s_speed_map[] = {
    100000,   /* STANDARD: 100 kHz */
    400000,   /* FAST:     400 kHz */
    1000000,  /* FAST+:    1 MHz（部分型号支持）*/
};

int zc_i2c_init(const zc_i2c_cfg_t *cfg)
{
    if (!cfg || cfg->id < 1 || cfg->id > I2C_INST_MAX) return -1;

    i2c_clk_enable(cfg->id);

    I2C_HandleTypeDef *h = &s_hi2c[cfg->id - 1];
    memset(h, 0, sizeof(*h));

    h->Instance             = s_inst_map[cfg->id - 1];
    h->Init.ClockSpeed      = s_speed_map[cfg->speed];
    h->Init.DutyCycle       = I2C_DUTYCYCLE_2;
    h->Init.OwnAddress1     = 0;
    h->Init.AddressingMode  = I2C_ADDRESSINGMODE_7BIT;
    h->Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    h->Init.OwnAddress2     = 0;
    h->Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    h->Init.NoStretchMode   = I2C_NOSTRETCH_DISABLE;

    return (HAL_I2C_Init(h) == HAL_OK) ? 0 : -1;
}

int zc_i2c_deinit(uint8_t id)
{
    if (id < 1 || id > I2C_INST_MAX) return -1;
    HAL_I2C_DeInit(&s_hi2c[id - 1]);
    return 0;
}

int zc_i2c_write_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                     const uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > I2C_INST_MAX) return -1;
    /* HAL 使用 8-bit 左移地址 */
    HAL_StatusTypeDef st = HAL_I2C_Mem_Write(
        &s_hi2c[id - 1],
        (uint16_t)(dev_addr << 1),
        reg_addr, I2C_MEMADD_SIZE_8BIT,
        (uint8_t *)data, len, timeout_ms);
    return (st == HAL_OK) ? 0 : -1;
}

int zc_i2c_read_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                    uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > I2C_INST_MAX) return -1;
    HAL_StatusTypeDef st = HAL_I2C_Mem_Read(
        &s_hi2c[id - 1],
        (uint16_t)(dev_addr << 1),
        reg_addr, I2C_MEMADD_SIZE_8BIT,
        data, len, timeout_ms);
    return (st == HAL_OK) ? 0 : -1;
}

int zc_i2c_probe(uint8_t id, uint8_t dev_addr, uint32_t timeout_ms)
{
    if (id < 1 || id > I2C_INST_MAX) return -1;
    HAL_StatusTypeDef st = HAL_I2C_IsDeviceReady(
        &s_hi2c[id - 1],
        (uint16_t)(dev_addr << 1), 3, timeout_ms);
    return (st == HAL_OK) ? 0 : -1;
}

int zc_i2c_write(uint8_t id, uint8_t dev_addr, const uint8_t *data,
                 uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > I2C_INST_MAX) return -1;
    HAL_StatusTypeDef st = HAL_I2C_Master_Transmit(
        &s_hi2c[id - 1],
        (uint16_t)(dev_addr << 1),
        (uint8_t *)data, len, timeout_ms);
    return (st == HAL_OK) ? 0 : -1;
}

int zc_i2c_read(uint8_t id, uint8_t dev_addr, uint8_t *data,
                uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > I2C_INST_MAX) return -1;
    HAL_StatusTypeDef st = HAL_I2C_Master_Receive(
        &s_hi2c[id - 1],
        (uint16_t)(dev_addr << 1),
        data, len, timeout_ms);
    return (st == HAL_OK) ? 0 : -1;
}

#endif /* BSP_USING_I2C */
