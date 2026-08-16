/**
 * @file    zc_light_comp.h
 * @brief   环境光照传感器测试组件公共接口（BH1750 等 I2C 光照传感器）
 *
 * 纯软件逻辑模块：只通过 zc_i2c_api.h 访问硬件，不依赖具体芯片头文件。
 */
#ifndef __ZC_LIGHT_COMP_H
#define __ZC_LIGHT_COMP_H

#include <stdint.h>

/**
 * @brief 光照传感器测试模块配置参数
 */
typedef struct {
    uint8_t  i2c_id;      /**< I2C 实例编号（对应 zc_i2c_api.h 的 id） */
    uint8_t  dev_addr;    /**< 传感器 7 位从地址（BH1750：ADDR 接 GND 为 0x23） */
} zc_light_cfg_t;

/**
 * @brief 初始化光照传感器测试模块（I2C 总线探测 + 传感器上电）
 * @param[in] cfg 配置参数
 * @return 0 成功，-1 失败（含总线探测无响应）
 */
int zc_light_init(const zc_light_cfg_t *cfg);

/**
 * @brief 读取一次光照强度
 * @param[out] lux 输出光照强度（单位 lux）
 * @return 0 成功，-1 失败
 */
int zc_light_read_lux(uint32_t *lux);

#endif /* __ZC_LIGHT_COMP_H */
