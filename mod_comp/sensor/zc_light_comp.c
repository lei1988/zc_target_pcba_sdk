/**
 * @file    zc_light_comp.c
 * @brief   环境光照传感器测试组件实现（BH1750）
 *
 * BH1750 采用裸操作码协议：命令与数据都不带寄存器地址字节，因此使用
 * zc_i2c_write() / zc_i2c_read() 裸读写原语，不使用 write_reg/read_reg。
 */
#include "zc_light_comp.h"
#include "zc_i2c_api.h"
#include "zc_timer_api.h"

/** @brief BH1750 操作码：断电 */
#define BH1750_OP_POWER_DOWN     0x00
/** @brief BH1750 操作码：上电（等待指令） */
#define BH1750_OP_POWER_ON       0x01
/** @brief BH1750 操作码：连续高分辨率模式（1 lx 分辨率，120ms 转换时间） */
#define BH1750_OP_CONT_H_RES     0x10

/** @brief BH1750 高分辨率模式下，原始计数值换算为 lux 的分母（数据手册给定系数 1.2） */
#define BH1750_LUX_DIV_NUM   5
#define BH1750_LUX_DIV_DEN   6

static zc_light_cfg_t s_cfg;
static uint8_t        s_inited;

int zc_light_init(const zc_light_cfg_t *cfg)
{
    uint8_t opcode;

    if (!cfg) return -1;

    s_cfg = *cfg;

    if (zc_i2c_probe(cfg->i2c_id, cfg->dev_addr, 50) != 0) {
        return -1;
    }

    opcode = BH1750_OP_POWER_ON;
    if (zc_i2c_write(cfg->i2c_id, cfg->dev_addr, &opcode, 1, 50) != 0) {
        return -1;
    }

    opcode = BH1750_OP_CONT_H_RES;
    if (zc_i2c_write(cfg->i2c_id, cfg->dev_addr, &opcode, 1, 50) != 0) {
        return -1;
    }

    /* 首次测量需要等待一次完整转换周期（数据手册标称 120ms，含裕量取 180ms） */
    zc_delay_ms(180);

    s_inited = 1;
    return 0;
}

int zc_light_read_lux(uint32_t *lux)
{
    uint8_t  buf[2];
    uint16_t raw;

    if (!s_inited || !lux) return -1;

    if (zc_i2c_read(s_cfg.i2c_id, s_cfg.dev_addr, buf, 2, 50) != 0) {
        return -1;
    }

    raw  = (uint16_t)((buf[0] << 8) | buf[1]);
    /* 数据手册：lux = raw / 1.2，此处用整数比 5/6 近似 1/1.2，避免浮点运算 */
    *lux = ((uint32_t)raw * BH1750_LUX_DIV_NUM) / BH1750_LUX_DIV_DEN;
    return 0;
}
