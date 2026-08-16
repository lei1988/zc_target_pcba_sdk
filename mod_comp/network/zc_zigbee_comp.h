/**
 * @file    zc_zigbee_comp.h
 * @brief   Zigbee/Thread测试组件公共接口
 *
 * 纯软件逻辑模块，通过 zc_*_api.h 契约访问硬件，不依赖具体芯片头文件。
 * 接口：UART/SPI。该组件由 tools/gen_mod_comp.py 生成，具体器件协议/换算可在此基础上精修。
 */
#ifndef __ZC_ZIGBEE_COMP_H
#define __ZC_ZIGBEE_COMP_H

#include <stdint.h>

/** @brief Zigbee/Thread自检配置（接口参数 + 测试参数） */
typedef struct {
    uint8_t  id;          /**< 接口实例编号 */
    uint8_t  ch;          /**< 通道号 */
    uint32_t freq_hz;     /**< 频率/波特率 */
    uint8_t  duty_pct;    /**< 占空比(%) */
    uint32_t dev_addr;    /**< 器件地址(探测用) */
    uint32_t pin;         /**< 引脚(ZC_PIN) */
    uint32_t vref_mv;     /**< 参考电压(mV) */
    uint32_t max_count;   /**< 满量程计数 */
    uint32_t timeout_ms;  /**< 超时(ms) */
    uint32_t sample_count;/**< 收发/采样次数 */
} zc_zigbee_selftest_cfg_t;

typedef enum {
    ZC_ZIGBEE_SELFTEST_PASS          = 0, /**< 通过 */
    ZC_ZIGBEE_SELFTEST_FAIL_NOT_INIT = 1, /**< 未初始化 */
    ZC_ZIGBEE_SELFTEST_FAIL_COMM     = 2, /**< 通信失败/无响应 */
    ZC_ZIGBEE_SELFTEST_FAIL_MISMATCH = 3, /**< 数据不一致 */
} zc_zigbee_selftest_code_t;

typedef enum {
    ZC_ZIGBEE_STEP_IDLE  = 0,
    ZC_ZIGBEE_STEP_CHECK = 1,
    ZC_ZIGBEE_STEP_RUN   = 2,
    ZC_ZIGBEE_STEP_JUDGE = 3,
    ZC_ZIGBEE_STEP_DONE  = 4,
} zc_zigbee_selftest_step_t;

typedef struct {
    zc_zigbee_selftest_code_t code; /**< 判定结果码 */
    zc_zigbee_selftest_step_t step; /**< 工作流最后步骤 */
    int32_t  value;            /**< 测量值/容量等，良品数据 */
} zc_zigbee_selftest_report_t;

int zc_zigbee_selftest(const zc_zigbee_selftest_cfg_t *cfg, zc_zigbee_selftest_report_t *rep);

#endif /* __ZC_ZIGBEE_COMP_H */
