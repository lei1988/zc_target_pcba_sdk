/**
 * @file    drv_i2c.c
 * @brief   I2C 外设驱动（GD32E50x, Cortex-M4）
 *
 * @author  zc_team
 * @date    2026-08-14
 * @version v1.0
 *
 * 使用 GD32 标准库 API 实现 zc_i2c_api.h 接口。
 * GD32E50x 支持 I2C0 ~ I2C2 共 3 个实例。
 */

#include "gd32e50x.h"
#include "zc_i2c_api.h"
#include <string.h>

#ifdef BSP_USING_I2C

#define I2C_INST_MAX  3

static uint32_t const s_inst_map[] = {
    I2C0, I2C1, I2C2,
};

static void i2c_clk_enable_static(uint8_t id)
{
    switch (id) {
    case 1:
        rcu_periph_clock_enable(RCU_I2C0);
        break;
    case 2:
        rcu_periph_clock_enable(RCU_I2C1);
        break;
    case 3:
        rcu_periph_clock_enable(RCU_I2C2);
        break;
    default:
        break;
    }
}

int zc_i2c_init(const zc_i2c_cfg_t *cfg)
{
    if ((cfg == NULL) || (cfg->id < 1) || (cfg->id > I2C_INST_MAX)) {
        return -1;
    }

    i2c_clk_enable_static(cfg->id);
    uint32_t i2c_periph = s_inst_map[cfg->id - 1];

    i2c_deinit(i2c_periph);

    uint32_t clk_speed = (cfg->speed == ZC_I2C_SPEED_FAST) ? 400000U : 100000U;
    i2c_clock_config(i2c_periph, clk_speed, I2C_DTCY_2);
    i2c_mode_addr_config(i2c_periph, I2C_I2CMODE_ENABLE, I2C_ADDFORMAT_7BITS, 0);
    i2c_enable(i2c_periph);

    return 0;
}

int zc_i2c_deinit(uint8_t id)
{
    if ((id < 1) || (id > I2C_INST_MAX)) return -1;
    i2c_deinit(s_inst_map[id - 1]);
    return 0;
}

int zc_i2c_write_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                     const uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    if ((id < 1) || (id > I2C_INST_MAX) || (data == NULL) || (len == 0)) return -1;

    uint32_t i2c_periph = s_inst_map[id - 1];
    uint32_t tick = timeout_ms * 1000U;
    while ((i2c_flag_get(i2c_periph, I2C_FLAG_I2CBSY) == SET) && (tick > 0)) tick--;
    if (tick == 0) return -1;

    i2c_master_write(i2c_periph, dev_addr, reg_addr, len, (uint8_t *)data, len);
    return 0;
}

int zc_i2c_read_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                    uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    if ((id < 1) || (id > I2C_INST_MAX) || (data == NULL) || (len == 0)) return -1;

    uint32_t i2c_periph = s_inst_map[id - 1];
    uint32_t tick = timeout_ms * 1000U;
    while ((i2c_flag_get(i2c_periph, I2C_FLAG_I2CBSY) == SET) && (tick > 0)) tick--;
    if (tick == 0) return -1;

    i2c_master_read(i2c_periph, dev_addr, reg_addr, len, data, len);
    return 0;
}

int zc_i2c_probe(uint8_t id, uint8_t dev_addr, uint32_t timeout_ms)
{
    uint8_t dummy = 0;
    return zc_i2c_read_reg(id, dev_addr, 0, &dummy, 1, timeout_ms);
}

#endif /* BSP_USING_I2C */
