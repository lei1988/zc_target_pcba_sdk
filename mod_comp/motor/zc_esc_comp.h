/**
 * @file    zc_esc_comp.h
 * @brief   电子调速器测试组件公共接口
 *
 * 纯软件逻辑模块，通过 zc_*_api.h 契约访问硬件，不依赖具体芯片头文件。
 * 接口：PWM。该组件由 tools/gen_mod_comp.py 生成，具体器件协议/换算可在此基础上精修。
 */
#ifndef __ZC_ESC_COMP_H
#define __ZC_ESC_COMP_H

#include <stdint.h>

/** @brief 电子调速器配置参数 */
typedef struct {
    uint8_t  pwm_timer;     /**< PWM 定时器编号 */
    uint8_t  pwm_channel;   /**< PWM 通道号 */
    uint32_t pwm_freq_hz;   /**< PWM 频率(Hz) */
    uint8_t  pwm_duty_pct;  /**< PWM 占空比(%) */
    uint32_t en_pin;        /**< 使能引脚(ZC_PIN)，0=无 */
    uint8_t  adc_id;        /**< ADC 实例编号，0=不采样 */
    uint8_t  adc_ch;        /**< ADC 通道号 */
    uint32_t adc_vref_mv;   /**< ADC 参考电压(mV) */
    uint32_t adc_max_count; /**< ADC 满量程计数 */
    uint32_t adc_shunt_mohm;/**< 采样电阻(毫欧)，0=不做电流判定 */
    int32_t  min_ma;        /**< 驱动电流下限(mA) */
    int32_t  max_ma;        /**< 驱动电流上限(mA) */
} zc_esc_cfg_t;

typedef enum {
    ZC_ESC_SELFTEST_PASS          = 0, /**< 通过 */
    ZC_ESC_SELFTEST_FAIL_NOT_INIT = 1, /**< 未初始化 */
    ZC_ESC_SELFTEST_FAIL_OPEN     = 2, /**< 开路 */
    ZC_ESC_SELFTEST_FAIL_SHORT    = 3, /**< 短路 */
} zc_esc_selftest_code_t;

typedef enum {
    ZC_ESC_STEP_IDLE  = 0,
    ZC_ESC_STEP_CHECK = 1,
    ZC_ESC_STEP_DRIVE = 2,
    ZC_ESC_STEP_JUDGE = 3,
    ZC_ESC_STEP_DONE  = 4,
} zc_esc_step_t;

typedef struct {
    uint32_t drive_ms; /**< 驱动时长(ms) */
} zc_esc_selftest_cfg_t;

typedef struct {
    zc_esc_selftest_code_t code; /**< 判定结果码 */
    zc_esc_step_t          step; /**< 工作流最后步骤 */
    int32_t  drive_ma;        /**< 驱动电流(mA)，良品数据 */
    uint32_t drive_ms;        /**< 驱动时长(ms) */
} zc_esc_selftest_report_t;

int zc_esc_init(const zc_esc_cfg_t *cfg);
int zc_esc_enable(void);
int zc_esc_disable(void);
int zc_esc_self_test(const zc_esc_selftest_cfg_t *cfg, zc_esc_selftest_report_t *rep);

#endif /* __ZC_ESC_COMP_H */
