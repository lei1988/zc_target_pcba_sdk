/**
 * @file    zc_speaker_comp.h
 * @brief   扬声器测试组件公共接口
 *
 * 纯软件逻辑模块：通过 zc_dac_api.h / zc_pwm_api.h / zc_i2s_api.h / zc_adc_api.h
 * 访问硬件，不依赖具体芯片头文件，可跨芯片平台复用。
 *
 * 支持三类接入：
 *   - DAC + 功放：输出正弦波；
 *   - PWM 模拟音频：占空比按正弦调制；
 *   - I2S/Class-D 数字功放：I2S 发送 PCM 正弦。
 *
 * 依据：《mod_comp/audio/测试计划.md》第 6 节。
 */
#ifndef __ZC_SPEAKER_COMP_H
#define __ZC_SPEAKER_COMP_H

#include <stdint.h>

/**
 * @brief 扬声器接入类型
 */
typedef enum {
    ZC_SPEAKER_TYPE_DAC = 0,   /**< DAC + 功放 */
    ZC_SPEAKER_TYPE_PWM = 1,   /**< PWM 模拟音频 */
    ZC_SPEAKER_TYPE_I2S = 2,   /**< I2S/Class-D 数字功放 */
} zc_speaker_type_t;

/**
 * @brief 扬声器测试模块配置参数
 *
 * 所有字段均来自 board_config.h 的引脚/参数宏，由 board_app.c 填充后传入
 * zc_speaker_init()，模块内部不内置任何默认阈值。
 */
typedef struct {
    zc_speaker_type_t type;        /**< 接入类型 */

    /* DAC */
    uint8_t  dac_id;               /**< DAC 实例编号（对应 zc_dac_api.h） */
    uint8_t  dac_ch;               /**< DAC 通道号（1/2） */
    uint32_t dac_vref_mv;          /**< DAC 参考电压（mV） */
    uint32_t amplitude_mv;         /**< 输出正弦幅度（mV），须 ≤ dac_vref_mv/2 */

    /* PWM 模拟音频 */
    uint8_t  pwm_timer;            /**< PWM 定时器编号 */
    uint8_t  pwm_channel;          /**< PWM 通道号（1~4） */
    uint32_t pwm_carrier_hz;       /**< PWM 载波频率（Hz） */

    /* I2S */
    uint8_t  i2s_id;               /**< I2S 实例编号（对应 zc_i2s_api.h） */
    uint32_t i2s_sample_rate_hz;   /**< I2S 采样率（Hz） */

    /* 公共 */
    uint32_t freq_hz;              /**< 测试正弦频率（Hz），典型 1000 */
    uint32_t sample_rate_hz;       /**< DAC/PWM 输出更新率（Hz） */

    /* 回采电流（开路/短路判定） */
    uint8_t  adc_id;               /**< ADC 实例编号，0 = 不采样 */
    uint8_t  adc_ch;               /**< ADC 通道号 */
    uint32_t adc_vref_mv;          /**< ADC 参考电压（mV） */
    uint32_t adc_max_count;        /**< ADC 满量程计数值 */
    uint32_t adc_shunt_mohm;       /**< 采样电阻（毫欧），0 = 不做电流判定 */
    int32_t  min_ma;               /**< 驱动电流下限（mA），低于判定开路 */
    int32_t  max_ma;               /**< 驱动电流上限（mA），高于判定短路 */
} zc_speaker_cfg_t;

/**
 * @brief 扬声器自检结果码
 */
typedef enum {
    ZC_SPEAKER_SELFTEST_PASS          = 0,  /**< 通过：驱动电流在合理区间（或未采样） */
    ZC_SPEAKER_SELFTEST_FAIL_NOT_INIT = 1,  /**< 未调用 zc_speaker_init() */
    ZC_SPEAKER_SELFTEST_FAIL_OPEN     = 2,  /**< 电流过低（未接/开路） */
    ZC_SPEAKER_SELFTEST_FAIL_SHORT    = 3,  /**< 电流过高（短路/过流） */
} zc_speaker_selftest_code_t;

/**
 * @brief 扬声器测试工作流步骤
 *
 * 与 zc_speaker_selftest_report_t.step 配合，用于定位"哪一步失败"。
 */
typedef enum {
    ZC_SPEAKER_STEP_IDLE  = 0,  /**< 未开始 */
    ZC_SPEAKER_STEP_CHECK = 1,  /**< 预检（初始化检查） */
    ZC_SPEAKER_STEP_DRIVE = 2,  /**< 输出正弦 */
    ZC_SPEAKER_STEP_JUDGE = 3,  /**< 判定（开路/短路） */
    ZC_SPEAKER_STEP_DONE  = 4,  /**< 完成（已安全关断） */
} zc_speaker_step_t;

/**
 * @brief 扬声器自检参数（仅流程参数）
 */
typedef struct {
    uint32_t duration_ms;          /**< 输出持续时间（ms） */
} zc_speaker_selftest_cfg_t;

/**
 * @brief 扬声器自检报告
 *
 * user/board 只需调用 zc_speaker_self_test() 后读本报告即可得到完整结论：
 *   - code == ZC_SPEAKER_SELFTEST_PASS：良品，外设数据见 drive_ma；
 *   - code != PASS：不良品，code 表失败类型，step 表失败发生在哪一步。
 */
typedef struct {
    zc_speaker_selftest_code_t code;   /**< 判定结果码 */
    zc_speaker_step_t          step;   /**< 工作流最后执行到的步骤 */
    int32_t  drive_ma;                 /**< 驱动期间平均电流（mA），未采样时为 0 */
    uint32_t duration_ms;              /**< 实际输出时长（ms） */
} zc_speaker_selftest_report_t;

/**
 * @brief 初始化扬声器测试模块（配置输出通道，不使能输出）
 * @param[in] cfg 配置参数
 * @return 0 成功，-1 参数无效
 */
int zc_speaker_init(const zc_speaker_cfg_t *cfg);

/**
 * @brief 使能扬声器输出
 * @return 0 成功，-1 未初始化
 */
int zc_speaker_enable(void);

/**
 * @brief 关闭扬声器输出（安全态）
 * @return 0 成功，-1 未初始化
 */
int zc_speaker_disable(void);

/**
 * @brief 执行一次扬声器自检（阻塞式）
 *
 * 流程：使能输出 -> 输出 duration_ms 的测试正弦 -> （可选）回采电流判定开路/短路
 * -> 无论结果如何最终关闭输出（安全关断）。
 *
 * 注意：声学判定（声压/频响/THD）由治具侧完成，本函数只负责激励发生与电气层判定。
 *
 * @param[in]  cfg 自检参数
 * @param[out] rep 输出自检报告
 * @return 0 成功执行（rep->code 里看是否通过），-1 参数无效
 */
int zc_speaker_self_test(const zc_speaker_selftest_cfg_t *cfg,
                         zc_speaker_selftest_report_t *rep);

#endif /* __ZC_SPEAKER_COMP_H */
