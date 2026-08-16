/**
 * @file    zc_fingerprint_comp.h
 * @brief   指纹传感器测试组件公共接口
 *
 * 纯软件逻辑模块，通过 zc_*_api.h 契约访问硬件，不依赖具体芯片头文件。
 * 接口：SPI。该组件由 tools/gen_mod_comp.py 生成，具体器件协议/换算可在此基础上精修。
 */
#ifndef __ZC_FINGERPRINT_COMP_H
#define __ZC_FINGERPRINT_COMP_H

#include <stdint.h>

/** @brief 指纹传感器配置参数 */
typedef struct {
    uint8_t  i2c_id;        /**< I2C 实例编号 */
    uint8_t  dev_addr;      /**< I2C 从设备地址 */
    uint8_t  reg_addr;      /**< 寄存器地址 */
    uint8_t  adc_id;        /**< ADC 实例编号 */
    uint8_t  adc_ch;        /**< ADC 通道号 */
    uint32_t adc_vref_mv;   /**< ADC 参考电压(mV) */
    uint32_t adc_max_count; /**< ADC 满量程计数 */
    uint32_t gpio_pin;      /**< GPIO 引脚(ZC_PIN) */
    uint8_t  uart_id;       /**< UART 实例编号 */
    uint8_t  spi_id;        /**< SPI 实例编号 */
} zc_fingerprint_cfg_t;

typedef enum {
    ZC_FINGERPRINT_SELFTEST_PASS           = 0, /**< 通过 */
    ZC_FINGERPRINT_SELFTEST_FAIL_NOT_INIT  = 1, /**< 未初始化 */
    ZC_FINGERPRINT_SELFTEST_FAIL_COMM      = 2, /**< 通信失败 */
    ZC_FINGERPRINT_SELFTEST_FAIL_NO_SIGNAL = 3, /**< 测量值过低 */
    ZC_FINGERPRINT_SELFTEST_FAIL_OVERLOAD  = 4, /**< 测量值过高 */
} zc_fingerprint_selftest_code_t;

typedef enum {
    ZC_FINGERPRINT_STEP_IDLE   = 0,
    ZC_FINGERPRINT_STEP_CHECK  = 1,
    ZC_FINGERPRINT_STEP_SAMPLE = 2,
    ZC_FINGERPRINT_STEP_JUDGE  = 3,
    ZC_FINGERPRINT_STEP_DONE   = 4,
} zc_fingerprint_step_t;

typedef struct {
    uint32_t sample_count; /**< 采样次数 */
    int32_t  min_value;    /**< 测量值下限 */
    int32_t  max_value;    /**< 测量值上限 */
} zc_fingerprint_selftest_cfg_t;

typedef struct {
    zc_fingerprint_selftest_code_t code;  /**< 判定结果码 */
    zc_fingerprint_step_t          step;  /**< 工作流最后步骤 */
    int32_t  value;            /**< 测量值（良品数据） */
    int32_t  peak;             /**< 峰值 */
} zc_fingerprint_selftest_report_t;

int zc_fingerprint_init(const zc_fingerprint_cfg_t *cfg);
int zc_fingerprint_read(int32_t *value);
int zc_fingerprint_self_test(const zc_fingerprint_selftest_cfg_t *cfg, zc_fingerprint_selftest_report_t *rep);

#endif /* __ZC_FINGERPRINT_COMP_H */
