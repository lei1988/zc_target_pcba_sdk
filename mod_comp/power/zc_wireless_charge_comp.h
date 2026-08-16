/**
 * @file    zc_wireless_charge_comp.h
 * @brief   无线充电测试组件公共接口
 *
 * 纯软件逻辑模块，通过 zc_*_api.h 契约访问硬件，不依赖具体芯片头文件。
 * 接口：PWM。该组件由 tools/gen_mod_comp.py 生成，具体器件协议/换算可在此基础上精修。
 */
#ifndef __ZC_WIRELESS_CHARGE_COMP_H
#define __ZC_WIRELESS_CHARGE_COMP_H

#include <stdint.h>

/** @brief 无线充电配置参数 */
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
} zc_wireless_charge_cfg_t;

typedef enum {
    ZC_WIRELESS_CHARGE_SELFTEST_PASS          = 0, /**< 通过 */
    ZC_WIRELESS_CHARGE_SELFTEST_FAIL_NOT_INIT = 1, /**< 未初始化 */
    ZC_WIRELESS_CHARGE_SELFTEST_FAIL_OPEN     = 2, /**< 开路 */
    ZC_WIRELESS_CHARGE_SELFTEST_FAIL_SHORT    = 3, /**< 短路 */
} zc_wireless_charge_selftest_code_t;

typedef enum {
    ZC_WIRELESS_CHARGE_STEP_IDLE  = 0,
    ZC_WIRELESS_CHARGE_STEP_CHECK = 1,
    ZC_WIRELESS_CHARGE_STEP_DRIVE = 2,
    ZC_WIRELESS_CHARGE_STEP_JUDGE = 3,
    ZC_WIRELESS_CHARGE_STEP_DONE  = 4,
} zc_wireless_charge_step_t;

typedef struct {
    uint32_t drive_ms; /**< 驱动时长(ms) */
} zc_wireless_charge_selftest_cfg_t;

typedef struct {
    zc_wireless_charge_selftest_code_t code; /**< 判定结果码 */
    zc_wireless_charge_step_t          step; /**< 工作流最后步骤 */
    int32_t  drive_ma;        /**< 驱动电流(mA)，良品数据 */
    uint32_t drive_ms;        /**< 驱动时长(ms) */
} zc_wireless_charge_selftest_report_t;

int zc_wireless_charge_init(const zc_wireless_charge_cfg_t *cfg);
int zc_wireless_charge_enable(void);
int zc_wireless_charge_disable(void);
int zc_wireless_charge_self_test(const zc_wireless_charge_selftest_cfg_t *cfg, zc_wireless_charge_selftest_report_t *rep);

#endif /* __ZC_WIRELESS_CHARGE_COMP_H */
