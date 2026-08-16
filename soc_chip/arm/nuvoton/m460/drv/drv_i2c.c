#include "zc_i2c_api.h"
#include "m460.h"
#include <string.h>

#ifdef BSP_USING_I2C

#define I2C_INST_MAX  4

static I2C_T * const s_inst_map[] =
{
    I2C0, I2C1, I2C2, I2C3
};

static void i2c_clk_enable(uint8_t id)
{
    switch (id)
    {
    case 1: CLK_EnableModuleClock(I2C0_MODULE); break;
    case 2: CLK_EnableModuleClock(I2C1_MODULE); break;
    case 3: CLK_EnableModuleClock(I2C2_MODULE); break;
    case 4: CLK_EnableModuleClock(I2C3_MODULE); break;
    default: break;
    }
}

/* ZC I2C 速度 → Nuvoton 时钟速率（Hz） */
static const uint32_t s_speed_map[] =
{
    100000,   /* ZC_I2C_SPEED_STANDARD: 100 kHz */
    400000,   /* ZC_I2C_SPEED_FAST:     400 kHz */
    1000000,  /* ZC_I2C_SPEED_FAST_PLUS: 1 MHz   */
};

int zc_i2c_init(const zc_i2c_cfg_t *cfg)
{
    if (!cfg || cfg->id < 1 || cfg->id > I2C_INST_MAX) return -1;

    i2c_clk_enable(cfg->id);

    I2C_T *i2c = s_inst_map[cfg->id - 1];

    /* 打开 I2C，主模式 */
    I2C_Open(i2c, s_speed_map[cfg->speed]);

    return 0;
}

int zc_i2c_deinit(uint8_t id)
{
    if (id < 1 || id > I2C_INST_MAX) return -1;

    I2C_Close(s_inst_map[id - 1]);

    return 0;
}

int zc_i2c_write_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                     const uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > I2C_INST_MAX) return -1;

    I2C_T *i2c = s_inst_map[id - 1];

    /* 先发送设备地址 + 寄存器地址，再发送数据 */
    uint8_t buf[256];
    uint16_t buf_len = 1 + len;

    if (buf_len > sizeof(buf)) return -1;

    buf[0] = reg_addr;
    if (len > 0 && data != NULL)
    {
        memcpy(&buf[1], data, len);
    }

    int32_t ret = I2C_MasterWrite(i2c, dev_addr, buf, buf_len, timeout_ms);

    return (ret == 0) ? 0 : -1;
}

int zc_i2c_read_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                    uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > I2C_INST_MAX) return -1;

    I2C_T *i2c = s_inst_map[id - 1];

    /* 先发送寄存器地址 */
    int32_t ret = I2C_MasterWrite(i2c, dev_addr, &reg_addr, 1, timeout_ms);
    if (ret != 0) return -1;

    /* 再读取数据 */
    ret = I2C_MasterRead(i2c, dev_addr, data, len, timeout_ms);

    return (ret == 0) ? 0 : -1;
}

int zc_i2c_probe(uint8_t id, uint8_t dev_addr, uint32_t timeout_ms)
{
    if (id < 1 || id > I2C_INST_MAX) return -1;

    I2C_T *i2c = s_inst_map[id - 1];

    /* 使用 I2C_Probe 检测设备是否存在 */
    int32_t ret = I2C_Probe(i2c, dev_addr, timeout_ms);

    return (ret == 0) ? 0 : -1;
}

#endif /* BSP_USING_I2C */
