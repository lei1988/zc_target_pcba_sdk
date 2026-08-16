/**
 * @file    zc_mic_comp.h
 * @brief   麦克风测试组件公共接口
 *
 * 纯软件逻辑模块：通过 zc_adc_api.h / zc_i2s_api.h 访问硬件，不依赖具体芯片头文件。
 *
 * 支持三类麦克风：
 *   - 模拟麦克风：MEMS 模拟输出，走 ADC 采样；
 *   - I2S 数字麦克风：I2S 从机输出，走 zc_i2s_recv；
 *   - PDM 数字麦克风：仓库当前无独立 PDM 契约，作为前置依赖（见《测试计划.md》5.2）。
 *
 * 依据：《mod_comp/audio/测试计划.md》第 5 节。
 */
#ifndef __ZC_MIC_COMP_H
#define __ZC_MIC_COMP_H

#include <stdint.h>

/**
 * @brief 麦克风接入类型
 */
typedef enum {
    ZC_MIC_TYPE_ANALOG = 0,   /**< 模拟，走 ADC */
    ZC_MIC_TYPE_I2S    = 1,   /**< I2S 数字，走 zc_i2s_recv */
    ZC_MIC_TYPE_PDM    = 2,   /**< PDM 数字（前置依赖，见测试计划 5.2） */
} zc_mic_type_t;

/**
 * @brief 麦克风测试模块配置参数
 */
typedef struct {
    zc_mic_type_t type;          /**< 麦克风类型 */

    /* 模拟 */
    uint8_t  adc_id;             /**< ADC 实例编号 */
    uint8_t  adc_ch;             /**< ADC 通道号 */
    uint32_t adc_vref_mv;        /**< ADC 参考电压（mV），兼作偏置基准（vref/2） */
    uint32_t adc_max_count;      /**< ADC 满量程计数值 */

    /* I2S / PDM */
    uint8_t  i2s_id;             /**< I2S 实例编号 */
    uint32_t sample_rate_hz;     /**< 采样率（Hz），用于估频/采样时长 */
    uint8_t  channels;           /**< 通道数（1 单声道 / 2 立体声） */
} zc_mic_cfg_t;

/**
 * @brief 麦克风自检结果码
 */
typedef enum {
    ZC_MIC_SELFTEST_PASS           = 0,  /**< 通过：激励下幅度在合理区间 */
    ZC_MIC_SELFTEST_FAIL_NOT_INIT  = 1,  /**< 未调用 zc_mic_init() */
    ZC_MIC_SELFTEST_FAIL_COMM      = 2,  /**< 链路无数据（I2S/PDM） */
    ZC_MIC_SELFTEST_FAIL_NO_SIGNAL = 3,  /**< 激励下幅度过低（未焊/开路） */
    ZC_MIC_SELFTEST_FAIL_OVERLOAD  = 4,  /**< 幅度过高（自激/过载） */
} zc_mic_selftest_code_t;

/**
 * @brief 麦克风测试工作流步骤
 *
 * 与 zc_mic_selftest_report_t.step 配合，用于定位"哪一步失败"。
 */
typedef enum {
    ZC_MIC_STEP_IDLE   = 0,  /**< 未开始 */
    ZC_MIC_STEP_CHECK  = 1,  /**< 预检（初始化检查） */
    ZC_MIC_STEP_SAMPLE = 2,  /**< 采样 */
    ZC_MIC_STEP_JUDGE  = 3,  /**< 判定（无响应/过载） */
    ZC_MIC_STEP_DONE   = 4,  /**< 完成 */
} zc_mic_step_t;

/**
 * @brief 麦克风自检参数
 */
typedef struct {
    uint32_t sample_count;        /**< 采样点数 */
    int32_t  sig_min_mv;          /**< 激励响应幅度下限（mV） */
    int32_t  sig_max_mv;          /**< 激励响应幅度上限（mV） */
} zc_mic_selftest_cfg_t;

/**
 * @brief 麦克风自检报告
 *
 * user/board 只需调用 zc_mic_self_test() 后读本报告即可得到完整结论：
 *   - code == ZC_MIC_SELFTEST_PASS：良品，外设数据见 rms_mv/peak_mv/est_freq_hz；
 *   - code != PASS：不良品，code 表失败类型，step 表失败发生在哪一步。
 */
typedef struct {
    zc_mic_selftest_code_t code;  /**< 判定结果码 */
    zc_mic_step_t          step;  /**< 工作流最后执行到的步骤 */
    int32_t  rms_mv;              /**< 采样 RMS（mV） */
    int32_t  peak_mv;             /**< 采样峰值（mV） */
    uint32_t est_freq_hz;         /**< 过零估频（Hz），无采样率时为 0 */
    int32_t  ch_rms_mv[4];        /**< 各通道 RMS（mV），单声道仅 [0] 有效 */
} zc_mic_selftest_report_t;

/**
 * @brief 初始化麦克风测试模块（配置 ADC/I2S）
 * @param[in] cfg 配置参数
 * @return 0 成功，-1 参数无效或类型不支持（如 PDM 前置依赖未就绪）
 */
int zc_mic_init(const zc_mic_cfg_t *cfg);

/**
 * @brief 采集一帧原始样本（已去偏置，有符号）
 * @param[out] buf 输出样本缓冲（int16，有符号）
 * @param[in]  len 样本数
 * @return 0 成功，-1 失败
 */
int zc_mic_read_block(int16_t *buf, uint16_t len);

/**
 * @brief 采样并计算 RMS（mV）
 * @param[out] rms_mv 输出 RMS
 * @return 0 成功，-1 失败
 */
int zc_mic_read_rms_mv(int32_t *rms_mv);

/**
 * @brief 执行一次麦克风自检（阻塞式）
 *
 * 采样 sample_count 点，计算 RMS/峰值/过零估频，与 sig_min_mv/sig_max_mv 比较判定
 * 无响应/过载/通过。需要治具侧在调用期间播放标准声激励（如 1kHz@94dBSPL）。
 *
 * @param[in]  cfg 自检参数
 * @param[out] rep 输出自检报告
 * @return 0 成功执行（rep->code 里看是否通过），-1 参数无效
 */
int zc_mic_self_test(const zc_mic_selftest_cfg_t *cfg,
                     zc_mic_selftest_report_t *rep);

#endif /* __ZC_MIC_COMP_H */
