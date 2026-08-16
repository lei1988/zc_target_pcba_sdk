#include "esp32c3_regs.h"
#include <stdint.h>

/* ESP32-C3 I2C uses DR_REG_I2C_EXT_BASE */
#define I2C_BASE DR_REG_I2C_EXT_BASE

int zc_i2c_init(uint32_t id, uint32_t freq)
{
    (void)id;
    /* ESP32-C3 APB clock is 80MHz */
    REG_WRITE(I2C_BASE + I2C_SCL_LOW_REG, 80000000 / freq / 2);
    REG_WRITE(I2C_BASE + I2C_SCL_HIGH_REG, 80000000 / freq / 2);
    REG_WRITE(I2C_BASE + I2C_CONF_REG, 1);
    return 0;
}

int zc_i2c_deinit(uint32_t id) { (void)id; REG_WRITE(I2C_BASE + I2C_CONF_REG, 0); return 0; }

int zc_i2c_write_reg(uint32_t id, uint32_t addr, uint32_t reg, const uint8_t *d, uint32_t n)
{
    (void)id;
    REG_WRITE(I2C_BASE + I2C_ADDR_REG, addr);
    REG_WRITE(I2C_BASE + I2C_CMD_REG, (1 << 0));
    while (REG_READ(I2C_BASE + I2C_STATUS_REG) & (1 << 12));
    REG_WRITE(I2C_BASE + I2C_DATA_REG, reg);
    while (!(REG_READ(I2C_BASE + I2C_STATUS_REG) & (1 << 15)));
    for (uint32_t i = 0; i < n; i++) {
        REG_WRITE(I2C_BASE + I2C_DATA_REG, d[i]);
        while (!(REG_READ(I2C_BASE + I2C_STATUS_REG) & (1 << 15)));
    }
    REG_WRITE(I2C_BASE + I2C_CMD_REG, (1 << 6));
    while (REG_READ(I2C_BASE + I2C_CMD_REG) & (1 << 6));
    return 0;
}

int zc_i2c_read_reg(uint32_t id, uint32_t addr, uint32_t reg, uint8_t *d, uint32_t n)
{
    (void)id;
    REG_WRITE(I2C_BASE + I2C_ADDR_REG, addr);
    REG_WRITE(I2C_BASE + I2C_CMD_REG, (1 << 0));
    while (REG_READ(I2C_BASE + I2C_STATUS_REG) & (1 << 12));
    REG_WRITE(I2C_BASE + I2C_DATA_REG, reg);
    while (!(REG_READ(I2C_BASE + I2C_STATUS_REG) & (1 << 15)));
    REG_WRITE(I2C_BASE + I2C_CMD_REG, (1 << 2));
    while (REG_READ(I2C_BASE + I2C_STATUS_REG) & (1 << 12));
    for (uint32_t i = 0; i < n; i++) {
        REG_WRITE(I2C_BASE + I2C_CMD_REG, (1 << 1));
        while (!(REG_READ(I2C_BASE + I2C_STATUS_REG) & (1 << 15)));
        d[i] = REG_READ(I2C_BASE + I2C_DATA_REG) & 0xFF;
    }
    return 0;
}

int zc_i2c_probe(uint32_t id, uint32_t addr)
{
    (void)id;
    REG_WRITE(I2C_BASE + I2C_ADDR_REG, addr);
    REG_WRITE(I2C_BASE + I2C_CMD_REG, (1 << 0));
    uint32_t t = 1000;
    while (--t && (REG_READ(I2C_BASE + I2C_STATUS_REG) & (1 << 12)));
    return t ? 0 : -1;
}
