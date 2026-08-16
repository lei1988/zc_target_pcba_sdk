/**
 * @file    drv_i2c.c
 * @brief   I2C 外设驱动（GD32L23x）
 *
 * @author  zc_team
 * @date    2026-08-14
 * @version v1.0
 *
 * 使用 GD32 标准库 API 实现 zc_i2c_api.h 接口。
 * GD32L23x 支持 I2C0 ~ I2C2 共 3 个实例。
 *
 * 注意：GD32L23x 的 I2C 外设是新一代（I2Cv2 风格）控制器，寄存器模型与
 * GD32F30x 等旧系列完全不同（没有 i2c_clock_config/i2c_mode_addr_config/
 * i2c_master_write/i2c_master_read 这些旧接口）。这里改用 GD32L23x 真实提供的
 * i2c_master_addressing + i2c_transfer_byte_number_config + i2c_start_on_bus
 * 序列实现（与 STM32 I2Cv2/HAL 的寄存器模型一致，同 GD32W51x）。
 */

#include "gd32l23x.h"
#include "zc_i2c_api.h"
#include <string.h>

#ifdef BSP_USING_I2C

/*======================== 私有常量 ================================*/

/** @brief I2C 实例数量：GD32L23x 支持 I2C0~I2C2 */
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

/**
 * @brief   根据目标 SCL 频率计算 I2C_TIMING 寄存器所需的 PSC/SCLH/SCLL
 *
 * I2C0/I2C1/I2C2 复位后默认时钟源均为 CKAPB1（RCU_I2CxSRC 复位值为 CKAPB1），
 * 这里按 CKAPB1 频率动态换算，避免硬编码某个固定系统时钟方案。
 * SCLH/SCLL 均为 8-bit 字段，通过遍历 PSC(0~15) 找到落在有效范围内的分频。
 *
 * @param   speed_hz   目标 SCL 频率（Hz）
 * @param   out_psc    输出：时序预分频
 * @param   out_sclh   输出：SCL 高电平计数
 * @param   out_scll   输出：SCL 低电平计数
 * @return  0=成功，-1=无法在有效范围内找到合适分频
 */
static int i2c_timing_calc_static(uint32_t speed_hz, uint32_t *out_psc,
                                  uint32_t *out_sclh, uint32_t *out_scll)
{
    uint32_t i2c_clk = rcu_clock_freq_get(CK_APB1);

    if ((speed_hz == 0) || (i2c_clk == 0)) {
        return -1;
    }

    for (uint32_t psc = 0; psc <= 15U; psc++) {
        uint32_t tick_freq   = i2c_clk / (psc + 1U);
        uint32_t total_ticks = tick_freq / speed_hz;

        if ((total_ticks >= 4U) && (total_ticks <= 510U)) {
            uint32_t scll = total_ticks / 2U;
            uint32_t sclh = total_ticks - scll;

            if (scll > 0U) {
                scll--;
            }
            if (sclh > 0U) {
                sclh--;
            }
            if (scll > 0xFFU) {
                scll = 0xFFU;
            }
            if (sclh > 0xFFU) {
                sclh = 0xFFU;
            }

            *out_psc  = psc;
            *out_sclh = sclh;
            *out_scll = scll;
            return 0;
        }
    }

    return -1;
}

/**
 * @brief   等待指定状态标志置位（带超时）
 *
 * @param   i2c_periph  I2C 外设基址
 * @param   flag        待等待的状态标志
 * @param   timeout_ms  超时时间（毫秒，粗略换算为循环计数）
 * @return  0=成功，-1=超时
 */
static int i2c_wait_flag_static(uint32_t i2c_periph, uint32_t flag, uint32_t timeout_ms)
{
    uint32_t wait = timeout_ms * 1000U;

    while ((i2c_flag_get(i2c_periph, flag) == RESET) && (wait > 0U)) {
        wait--;
    }
    return (wait == 0U) ? -1 : 0;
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

    /* 计算并配置 SCL 时序 */
    uint32_t clk_speed;
    switch (cfg->speed) {
    case ZC_I2C_SPEED_FAST_PLUS:
        clk_speed = 1000000U;
        break;
    case ZC_I2C_SPEED_FAST:
        clk_speed = 400000U;
        break;
    default:
        clk_speed = 100000U;
        break;
    }

    uint32_t psc = 0, sclh = 0, scll = 0;
    if (i2c_timing_calc_static(clk_speed, &psc, &sclh, &scll) != 0) {
        return -1;
    }

    /* 配置时序预分频（数据建立/保持延时使用最小安全值 1） */
    i2c_timing_config(i2c_periph, psc, 1U, 1U);
    /* 配置 SCL 高低电平计数 */
    i2c_master_clock_config(i2c_periph, sclh, scll);

    /* 数字噪声滤波器，使用默认（不禁用）配置 */
    i2c_digital_noise_filter_config(i2c_periph, FILTER_DISABLE);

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
 * 采用单次 START-STOP 事务：先发送 reg_addr，再连续发送 data，
 * 由硬件在最后一字节发送完成后自动生成 STOP（automatic end 模式）。
 *
 * @param   id          I2C 实例编号
 * @param   dev_addr    从设备地址（7bit，右对齐，函数内部左移一位）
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

    /* 等待总线空闲（I2CBSY 变为 0）*/
    uint32_t wait = timeout_ms * 1000U;
    while ((i2c_flag_get(i2c_periph, I2C_FLAG_I2CBSY) == SET) && (wait > 0U)) {
        wait--;
    }
    if (wait == 0U) {
        return -1;
    }

    /* 配置从设备地址（7bit 左移一位）+ 写方向 + 总字节数（reg_addr + data）*/
    i2c_master_addressing(i2c_periph, (uint32_t)dev_addr << 1, I2C_MASTER_TRANSMIT);
    i2c_transfer_byte_number_config(i2c_periph, (uint32_t)len + 1U);
    i2c_automatic_end_enable(i2c_periph);

    /* 生成 START，发送 reg_addr */
    i2c_start_on_bus(i2c_periph);

    if (i2c_wait_flag_static(i2c_periph, I2C_FLAG_TBE, timeout_ms) != 0) {
        return -1;
    }
    i2c_data_transmit(i2c_periph, reg_addr);

    for (uint16_t i = 0; i < len; i++) {
        if (i2c_wait_flag_static(i2c_periph, I2C_FLAG_TBE, timeout_ms) != 0) {
            return -1;
        }
        i2c_data_transmit(i2c_periph, data[i]);
    }

    /* 等待 STOP 条件生成完成 */
    if (i2c_wait_flag_static(i2c_periph, I2C_FLAG_STPDET, timeout_ms) != 0) {
        return -1;
    }
    i2c_flag_clear(i2c_periph, I2C_FLAG_STPDET);

    return 0;
}

/**
 * @brief   从从设备读寄存器
 *
 * 采用“写 reg_addr（不发 STOP）→ 重复 START → 读 len 字节（发 STOP）”的
 * 两阶段事务，等价于常见 I2C 器件的寄存器读取协议。
 *
 * @param   id          I2C 实例编号
 * @param   dev_addr    从设备地址（7bit，右对齐，函数内部左移一位）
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

    /* 等待总线空闲 */
    uint32_t wait = timeout_ms * 1000U;
    while ((i2c_flag_get(i2c_periph, I2C_FLAG_I2CBSY) == SET) && (wait > 0U)) {
        wait--;
    }
    if (wait == 0U) {
        return -1;
    }

    /* 阶段一：写 reg_addr，不生成 STOP（关闭 automatic end，等待 TC）*/
    i2c_master_addressing(i2c_periph, (uint32_t)dev_addr << 1, I2C_MASTER_TRANSMIT);
    i2c_transfer_byte_number_config(i2c_periph, 1U);
    i2c_automatic_end_disable(i2c_periph);

    i2c_start_on_bus(i2c_periph);

    if (i2c_wait_flag_static(i2c_periph, I2C_FLAG_TBE, timeout_ms) != 0) {
        return -1;
    }
    i2c_data_transmit(i2c_periph, reg_addr);

    if (i2c_wait_flag_static(i2c_periph, I2C_FLAG_TC, timeout_ms) != 0) {
        return -1;
    }

    /* 阶段二：重复 START，切换为读方向，读取 len 字节后生成 STOP */
    i2c_master_addressing(i2c_periph, (uint32_t)dev_addr << 1, I2C_MASTER_RECEIVE);
    i2c_transfer_byte_number_config(i2c_periph, (uint32_t)len);
    i2c_automatic_end_enable(i2c_periph);

    i2c_start_on_bus(i2c_periph);

    for (uint16_t i = 0; i < len; i++) {
        if (i2c_wait_flag_static(i2c_periph, I2C_FLAG_RBNE, timeout_ms) != 0) {
            return -1;
        }
        data[i] = (uint8_t)i2c_data_receive(i2c_periph);
    }

    /* 等待 STOP 条件生成完成 */
    if (i2c_wait_flag_static(i2c_periph, I2C_FLAG_STPDET, timeout_ms) != 0) {
        return -1;
    }
    i2c_flag_clear(i2c_periph, I2C_FLAG_STPDET);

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

    uint32_t i2c_periph = s_inst_map[id - 1];

    uint32_t wait = timeout_ms * 1000U;
    while ((i2c_flag_get(i2c_periph, I2C_FLAG_I2CBSY) == SET) && (wait > 0U)) {
        wait--;
    }
    if (wait == 0U) {
        return -1;
    }

    /* 发起一次 0 字节写事务，仅用地址应答判断设备是否存在 */
    i2c_master_addressing(i2c_periph, (uint32_t)dev_addr << 1, I2C_MASTER_TRANSMIT);
    i2c_transfer_byte_number_config(i2c_periph, 1U);
    i2c_automatic_end_enable(i2c_periph);

    i2c_start_on_bus(i2c_periph);

    /* 若从设备不存在，会产生 NACK 标志 */
    wait = timeout_ms * 1000U;
    while ((i2c_flag_get(i2c_periph, I2C_FLAG_NACK) == RESET) &&
           (i2c_flag_get(i2c_periph, I2C_FLAG_TBE) == RESET) && (wait > 0U)) {
        wait--;
    }

    int ret = 0;
    if ((wait == 0U) || (i2c_flag_get(i2c_periph, I2C_FLAG_NACK) == SET)) {
        ret = -1;
        i2c_flag_clear(i2c_periph, I2C_FLAG_NACK);
    } else {
        /* 应答成功，发送一个占位字节以结束事务 */
        i2c_data_transmit(i2c_periph, 0x00U);
    }

    i2c_wait_flag_static(i2c_periph, I2C_FLAG_STPDET, timeout_ms);
    i2c_flag_clear(i2c_periph, I2C_FLAG_STPDET);

    return ret;
}

#endif /* BSP_USING_I2C */
