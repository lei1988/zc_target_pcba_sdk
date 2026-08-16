/**
 * @file    drv_i2c.c
 * @brief   I2C 外设驱动（GD32F4xx）
 *
 * @author  zc_team
 * @date    2026-08-14
 * @version v1.0
 *
 * 使用 GD32 标准库 API 实现 zc_i2c_api.h 接口。
 * GD32F4xx 支持 I2C0 ~ I2C2 共 3 个实例。
 */

#include "gd32f4xx.h"
#include "zc_i2c_api.h"
#include <string.h>

#ifdef BSP_USING_I2C

/*======================== 私有常量 ================================*/

/** @brief I2C 实例数量：GD32F4xx 支持 I2C0~I2C2 */
#define I2C_INST_MAX  3

/*======================== 私有变量 ================================*/

/** @brief I2C 外设基址映射（索引 0=I2C0）*/
static uint32_t const s_inst_map[] = {
    I2C0, I2C1, I2C2,
};

/*======================== 私有函数 ================================*/

/**
 * @brief   使能指定 I2C 的时钟
 *
 * @param   id   I2C 实例编号（1=I2C0, 2=I2C1, 3=I2C2）
 */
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

/*======================== 接口实现 ================================*/

/**
 * @brief   初始化 I2C 外设（Master 模式）
 *
 * @param   cfg   I2C 配置（id 从 1 开始，speed 指定标准/快速模式）
 * @return  0=成功，-1=失败
 */
int zc_i2c_init(const zc_i2c_cfg_t *cfg)
{
    if ((cfg == NULL) || (cfg->id < 1) || (cfg->id > I2C_INST_MAX)) {
        return -1;
    }

    i2c_clk_enable_static(cfg->id);

    uint32_t i2c_periph = s_inst_map[cfg->id - 1];

    /* 复位 I2C */
    i2c_deinit(i2c_periph);

    /* 配置 I2C 时钟 */
    uint32_t clk_speed = (cfg->speed == ZC_I2C_SPEED_FAST) ? 400000U : 100000U;
    i2c_clock_config(i2c_periph, clk_speed, I2C_DTCY_2);

    /* 配置地址模式（7bit 地址，自身地址设为 0） */
    i2c_mode_addr_config(i2c_periph, I2C_I2CMODE_ENABLE, I2C_ADDFORMAT_7BITS, 0);

    /* 使能 I2C */
    i2c_enable(i2c_periph);

    return 0;
}

/**
 * @brief   反初始化 I2C 外设
 *
 * @param   id   I2C 实例编号
 * @return  0=成功，-1=失败
 */
int zc_i2c_deinit(uint8_t id)
{
    if ((id < 1) || (id > I2C_INST_MAX)) {
        return -1;
    }

    i2c_deinit(s_inst_map[id - 1]);
    return 0;
}

/**
 * @brief   向从设备写寄存器
 *
 * @param   id          I2C 实例编号
 * @param   dev_addr    从设备地址（7bit 左对齐）
 * @param   reg_addr    寄存器地址
 * @param   data        数据缓冲区
 * @param   len         数据长度
 * @param   timeout_ms  超时时间（毫秒）
 * @return  0=成功，-1=失败
 */
int zc_i2c_write_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                     const uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    if ((id < 1) || (id > I2C_INST_MAX) || (data == NULL) || (len == 0)) {
        return -1;
    }

    uint32_t i2c_periph = s_inst_map[id - 1];

    /* 等待 I2C 空闲 */
    uint32_t tick = timeout_ms * 1000U;
    while ((i2c_flag_get(i2c_periph, I2C_FLAG_I2CBSY) == SET) && (tick > 0)) {
        tick--;
    }
    if (tick == 0) {
        return -1;
    }

    /* 发送起始条件 + 设备地址（写） */
    i2c_master_write(i2c_periph, dev_addr, reg_addr, len,
                     (uint8_t *)data, len);

    return 0;
}

/**
 * @brief   从从设备读寄存器
 *
 * @param   id          I2C 实例编号
 * @param   dev_addr    从设备地址（7bit 左对齐）
 * @param   reg_addr    寄存器地址
 * @param   data        接收缓冲区
 * @param   len         数据长度
 * @param   timeout_ms  超时时间（毫秒）
 * @return  0=成功，-1=失败
 */
int zc_i2c_read_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                    uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    if ((id < 1) || (id > I2C_INST_MAX) || (data == NULL) || (len == 0)) {
        return -1;
    }

    uint32_t i2c_periph = s_inst_map[id - 1];

    /* 等待 I2C 空闲 */
    uint32_t tick = timeout_ms * 1000U;
    while ((i2c_flag_get(i2c_periph, I2C_FLAG_I2CBSY) == SET) && (tick > 0)) {
        tick--;
    }
    if (tick == 0) {
        return -1;
    }

    /* 发送起始条件 + 设备地址（写）+ reg_addr，然后重启 + 设备地址（读） */
    i2c_master_read(i2c_periph, dev_addr, reg_addr, len, data, len);

    return 0;
}

/**
 * @brief   I2C 总线探测 — 检测指定地址是否有设备响应
 *
 * @param   id          I2C 实例编号
 * @param   dev_addr    从设备地址（7bit 左对齐）
 * @param   timeout_ms  超时时间（毫秒）
 * @return  0=设备存在，-1=设备不存在或总线错误
 */
int zc_i2c_probe(uint8_t id, uint8_t dev_addr, uint32_t timeout_ms)
{
    if ((id < 1) || (id > I2C_INST_MAX)) {
        return -1;
    }

    uint8_t dummy = 0;

    /* 尝试读取 1 字节来探测设备 */
    int ret = zc_i2c_read_reg(id, dev_addr, 0, &dummy, 1, timeout_ms);
    if (ret == 0) {
        return 0;
    }
    return -1;
}

#endif /* BSP_USING_I2C */
