#include "esp32s3_regs.h"
#include "zc_i2c_api.h"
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

int zc_i2c_init(const zc_i2c_cfg_t *cfg)
{
    if (!cfg) return -1;
    uint32_t freq = 100000;
    if (cfg->speed == ZC_I2C_SPEED_FAST) freq = 400000;
    if (cfg->speed == ZC_I2C_SPEED_FAST_PLUS) freq = 1000000;
    uint32_t half = APB_CLK_FREQ / freq / 2;
    if (half < 1) half = 1;
    if (half > 0x1FF) half = 0x1FF;
    REG_WRITE(I2C_SCL_LOW_PERIOD_REG, half);
    REG_WRITE(I2C_SCL_HIGH_PERIOD_REG, half);
    REG_WRITE(I2C_TO_REG, 0x10 | (1U << 5)); /* timeout=16, enable */
    return 0;
}

int zc_i2c_deinit(uint8_t id) { (void)id; return 0; }

int zc_i2c_write_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                     const uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    (void)id; (void)timeout_ms;
    int ci = 0;

    /* Write slave addr */
    i2c_comd_write(ci++, I2C_CMD_WRITE, 1, 1);
    REG_WRITE(I2C_DATA_REG, (uint8_t)((dev_addr & 0x7F) << 1));

    /* Write register offset */
    i2c_comd_write(ci++, I2C_CMD_WRITE, 1, 1);
    REG_WRITE(I2C_DATA_REG, (uint8_t)(reg_addr & 0xFF));

    /* Write data bytes */
    for (uint16_t i = 0; i < len && i < 6; i++) {
        i2c_comd_write(ci++, I2C_CMD_WRITE, 1, 1);
        REG_WRITE(I2C_DATA_REG, data[i]);
    }

    /* Stop + End */
    i2c_comd_write(ci++, I2C_CMD_STOP, 0, 0);
    i2c_comd_write(ci, I2C_CMD_END, 0, 0);

    REG_WRITE(I2C_CTR_REG, I2C_TRANS_START);
    while (!(REG_READ(I2C_INT_RAW_REG) & I2C_END_DETECT_INT_RAW));
    REG_WRITE(I2C_INT_CLR_REG, I2C_END_DETECT_INT_CLR);
    return 0;
}

int zc_i2c_read_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                    uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    (void)id; (void)timeout_ms;
    int ci = 0;

    /* Write slave addr + reg offset */
    i2c_comd_write(ci++, I2C_CMD_WRITE, 1, 1);
    REG_WRITE(I2C_DATA_REG, (uint8_t)((dev_addr & 0x7F) << 1));
    i2c_comd_write(ci++, I2C_CMD_WRITE, 1, 1);
    REG_WRITE(I2C_DATA_REG, (uint8_t)(reg_addr & 0xFF));

    /* Restart + write addr with read bit */
    i2c_comd_write(ci++, I2C_CMD_RSTART, 0, 0);
    i2c_comd_write(ci++, I2C_CMD_WRITE, 1, 1);
    REG_WRITE(I2C_DATA_REG, (uint8_t)(((dev_addr & 0x7F) << 1) | 1));

    /* Read n bytes */
    for (uint16_t i = 0; i < len && i < 4; i++) {
        i2c_comd_write(ci++, I2C_CMD_READ, 1, 0);
        data[i] = REG_READ(I2C_DATA_REG) & 0xFF;
    }

    /* Stop + End */
    i2c_comd_write(ci++, I2C_CMD_STOP, 0, 0);
    i2c_comd_write(ci, I2C_CMD_END, 0, 0);

    REG_WRITE(I2C_CTR_REG, I2C_TRANS_START);
    while (!(REG_READ(I2C_INT_RAW_REG) & I2C_END_DETECT_INT_RAW));
    REG_WRITE(I2C_INT_CLR_REG, I2C_END_DETECT_INT_CLR);
    return 0;
}

int zc_i2c_probe(uint8_t id, uint8_t dev_addr, uint32_t timeout_ms)
{
    (void)id; (void)timeout_ms;
    i2c_comd_write(0, I2C_CMD_WRITE, 1, 1);
    REG_WRITE(I2C_DATA_REG, (uint8_t)((dev_addr & 0x7F) << 1));
    i2c_comd_write(1, I2C_CMD_STOP, 0, 0);
    i2c_comd_write(2, I2C_CMD_END, 0, 0);

    REG_WRITE(I2C_CTR_REG, I2C_TRANS_START);
    uint32_t t = 10000;
    while (--t && !(REG_READ(I2C_INT_RAW_REG) & I2C_END_DETECT_INT_RAW));
    REG_WRITE(I2C_INT_CLR_REG, I2C_END_DETECT_INT_CLR);
    return t ? 0 : -1;
}

int zc_i2c_write(uint8_t id, uint8_t dev_addr, const uint8_t *data,
                 uint16_t len, uint32_t timeout_ms)
{
    (void)id; (void)timeout_ms;
    int ci = 0;

    /* Write slave addr */
    i2c_comd_write(ci++, I2C_CMD_WRITE, 1, 1);
    REG_WRITE(I2C_DATA_REG, (uint8_t)((dev_addr & 0x7F) << 1));

    /* Write data bytes (裸写，无寄存器地址) */
    for (uint16_t i = 0; i < len && i < 7; i++) {
        i2c_comd_write(ci++, I2C_CMD_WRITE, 1, 1);
        REG_WRITE(I2C_DATA_REG, data[i]);
    }

    i2c_comd_write(ci++, I2C_CMD_STOP, 0, 0);
    i2c_comd_write(ci, I2C_CMD_END, 0, 0);

    REG_WRITE(I2C_CTR_REG, I2C_TRANS_START);
    while (!(REG_READ(I2C_INT_RAW_REG) & I2C_END_DETECT_INT_RAW));
    REG_WRITE(I2C_INT_CLR_REG, I2C_END_DETECT_INT_CLR);
    return 0;
}

int zc_i2c_read(uint8_t id, uint8_t dev_addr, uint8_t *data,
                uint16_t len, uint32_t timeout_ms)
{
    (void)id; (void)timeout_ms;
    int ci = 0;

    /* Write slave addr with read bit */
    i2c_comd_write(ci++, I2C_CMD_WRITE, 1, 1);
    REG_WRITE(I2C_DATA_REG, (uint8_t)(((dev_addr & 0x7F) << 1) | 1));

    /* Read n bytes (裸读，无寄存器地址) */
    for (uint16_t i = 0; i < len && i < 7; i++) {
        i2c_comd_write(ci++, I2C_CMD_READ, 1, 0);
        data[i] = REG_READ(I2C_DATA_REG) & 0xFF;
    }

    i2c_comd_write(ci++, I2C_CMD_STOP, 0, 0);
    i2c_comd_write(ci, I2C_CMD_END, 0, 0);

    REG_WRITE(I2C_CTR_REG, I2C_TRANS_START);
    while (!(REG_READ(I2C_INT_RAW_REG) & I2C_END_DETECT_INT_RAW));
    REG_WRITE(I2C_INT_CLR_REG, I2C_END_DETECT_INT_CLR);
    return 0;
}
