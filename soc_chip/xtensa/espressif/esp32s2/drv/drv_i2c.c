#include "esp32s2_regs.h"
#include <stdint.h>

/*
 * ESP32-S3 I2C non-FIFO (command) mode driver.
 *
 * I2C_COMDn_REG contains a 14-bit command field (I2C_COMMANDn) encoding:
 *   op_code [13:11]  - 0:RSTART, 1:WRITE, 2:READ, 3:STOP, 4:END
 *   byte_num [10:0]  - number of bytes (for WRITE/READ)
 *   ack_check_en [bit...], ack_exp, ack_val are encoded in the same field.
 *
 * Simplified encoding used here (matches ESP-IDF typical pattern):
 *   ((op_code << 11) | byte_num) with ACK checking for WRITE commands.
 */

#define I2C_CMD_RSTART  0
#define I2C_CMD_WRITE   1
#define I2C_CMD_READ    2
#define I2C_CMD_STOP    3
#define I2C_CMD_END     4

#define I2C_COMD_OPCODE_S  11
#define I2C_COMD_BYTENUM_M 0x7FF
#define I2C_COMD_CHECK_ACK 0x4000  /* typical ESP-IDF ACK check flag in bit 14 */

static inline void i2c_comd_write(int idx, int opcode, int bytes, int check_ack)
{
    uint32_t v = ((uint32_t)opcode << I2C_COMD_OPCODE_S) | (bytes & I2C_COMD_BYTENUM_M);
    if (check_ack) v |= I2C_COMD_CHECK_ACK;
    REG_WRITE(I2C_COMD0_REG + idx * 4, v);
}

int zc_i2c_init(uint32_t id, uint32_t freq)
{
    (void)id;
    uint32_t half = APB_CLK_FREQ / freq / 2;
    if (half < 1) half = 1;
    if (half > 0x1FF) half = 0x1FF;
    REG_WRITE(I2C_SCL_LOW_PERIOD_REG, half);
    REG_WRITE(I2C_SCL_HIGH_PERIOD_REG, half);
    REG_WRITE(I2C_TO_REG, 0x10 | (1U << 5)); /* timeout=16, enable */
    return 0;
}

int zc_i2c_deinit(uint32_t id) { (void)id; return 0; }

int zc_i2c_write_reg(uint32_t id, uint32_t addr, uint32_t reg, const uint8_t *d, uint32_t n)
{
    (void)id;
    int ci = 0;

    /* Write slave addr */
    i2c_comd_write(ci++, I2C_CMD_WRITE, 1, 1);
    REG_WRITE(I2C_DATA_REG, (uint8_t)((addr & 0x7F) << 1));

    /* Write register offset */
    i2c_comd_write(ci++, I2C_CMD_WRITE, 1, 1);
    REG_WRITE(I2C_DATA_REG, (uint8_t)(reg & 0xFF));

    /* Write data bytes */
    for (uint32_t i = 0; i < n && i < 6; i++) {
        i2c_comd_write(ci++, I2C_CMD_WRITE, 1, 1);
        REG_WRITE(I2C_DATA_REG, d[i]);
    }

    /* Stop */
    i2c_comd_write(ci++, I2C_CMD_STOP, 0, 0);
    /* End */
    i2c_comd_write(ci, I2C_CMD_END, 0, 0);

    REG_WRITE(I2C_CTR_REG, I2C_TRANS_START);
    while (!(REG_READ(I2C_INT_RAW_REG) & I2C_END_DETECT_INT_RAW));
    REG_WRITE(I2C_INT_CLR_REG, I2C_END_DETECT_INT_CLR);
    return 0;
}

int zc_i2c_read_reg(uint32_t id, uint32_t addr, uint32_t reg, uint8_t *d, uint32_t n)
{
    (void)id;
    int ci = 0;

    /* Write slave addr + reg offset */
    i2c_comd_write(ci++, I2C_CMD_WRITE, 1, 1);
    REG_WRITE(I2C_DATA_REG, (uint8_t)((addr & 0x7F) << 1));
    i2c_comd_write(ci++, I2C_CMD_WRITE, 1, 1);
    REG_WRITE(I2C_DATA_REG, (uint8_t)(reg & 0xFF));

    /* Restart + write addr with read bit */
    i2c_comd_write(ci++, I2C_CMD_RSTART, 0, 0);
    i2c_comd_write(ci++, I2C_CMD_WRITE, 1, 1);
    REG_WRITE(I2C_DATA_REG, (uint8_t)(((addr & 0x7F) << 1) | 1));

    /* Read n bytes */
    for (uint32_t i = 0; i < n && i < 4; i++) {
        i2c_comd_write(ci++, I2C_CMD_READ, 1, 0);
        d[i] = REG_READ(I2C_DATA_REG) & 0xFF;
    }

    /* Stop + End */
    i2c_comd_write(ci++, I2C_CMD_STOP, 0, 0);
    i2c_comd_write(ci, I2C_CMD_END, 0, 0);

    REG_WRITE(I2C_CTR_REG, I2C_TRANS_START);
    while (!(REG_READ(I2C_INT_RAW_REG) & I2C_END_DETECT_INT_RAW));
    REG_WRITE(I2C_INT_CLR_REG, I2C_END_DETECT_INT_CLR);
    return 0;
}

int zc_i2c_probe(uint32_t id, uint32_t addr)
{
    (void)id;
    i2c_comd_write(0, I2C_CMD_WRITE, 1, 1);
    REG_WRITE(I2C_DATA_REG, (uint8_t)((addr & 0x7F) << 1));
    i2c_comd_write(1, I2C_CMD_STOP, 0, 0);
    i2c_comd_write(2, I2C_CMD_END, 0, 0);

    REG_WRITE(I2C_CTR_REG, I2C_TRANS_START);
    uint32_t t = 10000;
    while (--t && !(REG_READ(I2C_INT_RAW_REG) & I2C_END_DETECT_INT_RAW));
    REG_WRITE(I2C_INT_CLR_REG, I2C_END_DETECT_INT_CLR);
    return t ? 0 : -1;
}
