/**
 * @file    zc_buzzer_comp.h
 * @brief   蜂鸣器测试组件公共接口
 *
 * 纯软件逻辑模块：只通过 zc_gpio_api.h / zc_pwm_api.h / zc_adc_api.h 访问硬件，
 * 不直接依赖任何具体芯片头文件，可跨芯片平台复用。
 *
 * 支持两类蜂鸣器：
 *   - 有源蜂鸣器：内置振荡器，GPIO 电平直驱即发声；
 *   - 无源蜂鸣器：需外部 PWM 方波驱动才发声。
 *
 * 依据：《mod_comp/audio/测试计划.md》第 4 节。
 */
#ifndef __ZC_BUZZER_COMP_H
#define __ZC_BUZZER_COMP_H

#include <stdint.h>

/**
 * @brief 蜂鸣器类型
 */
typedef enum {
    ZC_BUZZER_TYPE_ACTIVE  = 0,   /**< 有源：GPIO 电平直驱 */
    ZC_BUZZER_TYPE_PASSIVE = 1,   /**< 无源：PWM 方波驱动 */
} zc_buzzer_type_t;

/**
 * @brief 蜂鸣器测试模块配置参数
 *
 * 所有字段均来自 board_config.h 的引脚/参数宏，由 board_app.c 填充后传入
 * zc_buzzer_init()，模块内部不感知具体芯片型号，也不内置任何默认阈值。
 */
typedef struct {
    zc_buzzer_type_t type;       /**< 蜂鸣器类型 */

    /* 有源蜂鸣器 */
    uint32_t gpio_pin;           /**< 驱动引脚（ZC_PIN 编码） */
    uint8_t  active_level;       /**< 发声有效电平（0/1） */

    /* 无源蜂鸣器 */
    uint8_t  pwm_timer;          /**< PWM 定时器编号（对应 zc_pwm_api.h 的 timer_id） */
    uint8_t  pwm_channel;        /**< PWM 通道号（1~4） */
    uint32_t pwm_freq_hz;        /**< 额定发声频率（Hz），如 2700 */
    uint8_t  pwm_duty_pct;       /**< 占空比（%），典型 50 */

    /* 可选：驱动使能脚（0 = 无） */
    uint32_t en_pin;             /**< 使能引脚（ZC_PIN 编码），高电平有效，0 表示不使用 */

    /* 可选：驱动回路电流采样（用于开路/短路判定） */
    uint8_t  adc_id;             /**< ADC 实例编号，0 = 不采样 */
    uint8_t  adc_ch;             /**< ADC 通道号 */
    uint32_t adc_vref_mv;        /**< ADC 参考电压（mV） */
    uint32_t adc_max_count;      /**< ADC 满量程计数值（12-bit 填 4095） */
    uint32_t adc_shunt_mohm;     /**< 采样电阻（毫欧），0 = 不做电流判定 */
    int32_t  min_ma;             /**< 驱动电流下限（mA），低于判定开路 */
    int32_t  max_ma;             /**< 驱动电流上限（mA），高于判定短路 */
} zc_buzzer_cfg_t;

/**
 * @brief 蜂鸣器自检结果码
 */
typedef enum {
    ZC_BUZZER_SELFTEST_PASS          = 0,  /**< 通过：驱动流程正常（有电流采样时电流在合理区间） */
    ZC_BUZZER_SELFTEST_FAIL_NOT_INIT = 1,  /**< 未调用 zc_buzzer_init() */
    ZC_BUZZER_SELFTEST_FAIL_OPEN     = 2,  /**< 驱动电流过低（未焊/开路） */
    ZC_BUZZER_SELFTEST_FAIL_SHORT    = 3,  /**< 驱动电流过高（短路） */
} zc_buzzer_selftest_code_t;

/**
 * @brief 蜂鸣器测试工作流步骤
 *
 * 与 zc_buzzer_selftest_report_t.step 配合，用于定位"哪一步失败"。
 */
typedef enum {
    ZC_BUZZER_STEP_IDLE  = 0,  /**< 未开始 */
    ZC_BUZZER_STEP_CHECK = 1,  /**< 预检（初始化检查） */
    ZC_BUZZER_STEP_DRIVE = 2,  /**< 驱动发声 */
    ZC_BUZZER_STEP_JUDGE = 3,  /**< 判定（开路/短路） */
    ZC_BUZZER_STEP_DONE  = 4,  /**< 完成（已安全关断） */
} zc_buzzer_step_t;

/**
 * @brief 蜂鸣器自检参数（仅流程参数，阈值在 zc_buzzer_cfg_t）
 */
typedef struct {
    uint32_t drive_ms;           /**< 驱动时长（ms），用于稳定发声后采样 */
} zc_buzzer_selftest_cfg_t;

/**
 * @brief 蜂鸣器自检报告
 *
 * user/board 只需调用 zc_buzzer_self_test() 后读本报告即可得到完整结论：
 *   - code == ZC_BUZZER_SELFTEST_PASS：良品，外设数据见 drive_ma；
 *   - code != PASS：不良品，code 表失败类型，step 表失败发生在哪一步。
 */
typedef struct {
    zc_buzzer_selftest_code_t code;   /**< 判定结果码 */
    zc_buzzer_step_t          step;   /**< 工作流最后执行到的步骤 */
    int32_t  drive_ma;                /**< 驱动期间实测电流（mA），未采样时为 0 */
    uint32_t drive_ms;                /**< 实际驱动时长（ms） */
} zc_buzzer_selftest_report_t;

/**
 * @brief 初始化蜂鸣器测试模块（配置 GPIO/PWM，不使能输出）
 * @param[in] cfg 配置参数
 * @return 0 成功，-1 参数无效
 */
int zc_buzzer_init(const zc_buzzer_cfg_t *cfg);

/**
 * @brief 使能蜂鸣器发声（有源：置有效电平；无源：启动 PWM）
 * @return 0 成功，-1 未初始化
 */
int zc_buzzer_enable(void);

/**
 * @brief 关闭蜂鸣器（有源：恢复无效电平；无源：停止 PWM）
 * @return 0 成功，-1 未初始化
 */
int zc_buzzer_disable(void);

/**
 * @brief 执行一次蜂鸣器自检（阻塞式）
 *
 * 流程：使能发声 -> 驱动 drive_ms -> （可选）采样驱动电流判定开路/短路 ->
 * 无论结果如何最终关闭输出（安全关断）。
 *
 * 注意：声学判定（是否真的发声、频率是否正确）由治具侧完成，本函数只负责
 * 驱动信号与电气层判定。
 *
 * @param[in]  cfg 自检参数
 * @param[out] rep 输出自检报告
 * @return 0 成功执行（rep->code 里看是否通过），-1 参数无效
 */
int zc_buzzer_self_test(const zc_buzzer_selftest_cfg_t *cfg,
                        zc_buzzer_selftest_report_t *rep);

#endif /* __ZC_BUZZER_COMP_H */
