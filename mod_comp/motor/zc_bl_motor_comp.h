/**
 * @file    zc_bl_motor_comp.h
 * @brief   无刷电机 FOC（磁场定向控制）测试组件公共接口
 *
 * 纯软件逻辑模块：只通过 zc_pwm_api.h / zc_adc_api.h / zc_gpio_api.h 访问硬件，
 * 不直接依赖任何具体芯片头文件，可跨芯片平台复用。
 *
 * 算法链路：ADC 采样 Ia/Ib -> Clarke 变换 -> Park 变换 -> 电流环 PI ->
 *           逆 Park 变换 -> SVPWM 占空比计算 -> 输出到三路互补 PWM。
 */
#ifndef __ZC_BL_MOTOR_COMP_H
#define __ZC_BL_MOTOR_COMP_H

#include <stdint.h>

/**
 * @brief 电机测试模块运行状态
 */
typedef enum {
    ZC_BL_MOTOR_STATE_IDLE  = 0,  /**< 未使能，PWM 输出为零 */
    ZC_BL_MOTOR_STATE_ALIGN = 1,  /**< 转子预定位阶段 */
    ZC_BL_MOTOR_STATE_RUN   = 2,  /**< 闭环运行阶段 */
    ZC_BL_MOTOR_STATE_FAULT = 3,  /**< 故障停机 */
} zc_bl_motor_state_t;

/**
 * @brief 电机测试模块配置参数
 *
 * 所有字段均来自 board_config.h 的引脚/参数宏，由 board_app.c 填充后传入
 * zc_bl_motor_init()，模块内部不感知具体芯片型号。
 */
typedef struct {
    uint8_t  pwm_timer;        /**< PWM 定时器编号（对应 zc_pwm_api.h 的 timer_id） */
    uint8_t  ch_u;              /**< U 相 PWM 通道号（1~4） */
    uint8_t  ch_v;              /**< V 相 PWM 通道号 */
    uint8_t  ch_w;              /**< W 相 PWM 通道号 */
    uint32_t pwm_freq_hz;      /**< SVPWM 载波频率（Hz） */

    uint8_t  adc_id;            /**< ADC 实例编号 */
    uint8_t  adc_ch_ia;         /**< Ia 电流采样通道号 */
    uint8_t  adc_ch_ib;         /**< Ib 电流采样通道号 */
    uint32_t adc_vref_mv;      /**< ADC 参考电压（mV） */

    /**
     * ADC 满量程计数值（例如 12-bit ADC 填 4095，10-bit 填 1023）。
     *
     * zc_adc_api.h 的契约本身没有声明 ADC 位宽（各芯片 drv/drv_adc.c 自行
     * 决定），仓库内目前已实现的驱动均为 12-bit，但不能假设未来接入的芯片
     * 都是如此——本字段由项目集成层（board_config.h）按实际芯片位宽显式
     * 填写，模块内部只使用这个字段计算零电流中心点，不再假设固定 12-bit。
     */
    uint32_t adc_max_count;

    uint32_t en_pin;            /**< 驱动器使能引脚（ZC_PIN 编码），高电平有效 */
    uint32_t fault_pin;         /**< 驱动器故障输入引脚（ZC_PIN 编码），低电平触发 */

    int16_t  pi_kp;              /**< 电流环 PI 比例系数（Q12 定点，4096=1.0） */
    int16_t  pi_ki;              /**< 电流环 PI 积分系数（Q12 定点） */
    int16_t  iq_ref;             /**< q 轴电流参考值（测试用固定值，非闭环调速） */
} zc_bl_motor_cfg_t;

/**
 * @brief 电机测试结果
 */
typedef struct {
    zc_bl_motor_state_t state;   /**< 当前状态 */
    int32_t  ia_ma;               /**< 最近一次采样的 Ia（mA） */
    int32_t  ib_ma;               /**< 最近一次采样的 Ib（mA） */
    uint8_t  fault;                /**< 1=故障引脚已触发 */
} zc_bl_motor_result_t;

/**
 * @brief 初始化电机测试模块（配置 PWM/ADC/GPIO，不使能输出）
 * @param[in] cfg 配置参数，调用方需保证其生命周期覆盖模块使用期间
 * @return 0 成功，-1 失败
 */
int zc_bl_motor_init(const zc_bl_motor_cfg_t *cfg);

/**
 * @brief 使能电机输出，进入 ALIGN -> RUN 状态迁移
 * @return 0 成功，-1 失败（如未初始化）
 */
int zc_bl_motor_enable(void);

/**
 * @brief 关闭电机输出，回到 IDLE 状态
 * @return 0 成功，-1 失败
 */
int zc_bl_motor_disable(void);

/**
 * @brief 执行一次控制周期（采样 -> 变换 -> PI -> SVPWM -> 输出）
 *
 * 由调用方周期性调用（建议周期与 PWM 载波周期一致或为其整数倍），
 * 本模块不自行创建定时器或任务。
 *
 * @return 0 成功，-1 失败
 */
int zc_bl_motor_step(void);

/**
 * @brief 读取最近一次测试结果
 * @param[out] result 输出结果
 * @return 0 成功，-1 参数无效
 */
int zc_bl_motor_get_result(zc_bl_motor_result_t *result);

/**
 * @brief 自检判定结果码
 */
typedef enum {
    ZC_BL_MOTOR_SELFTEST_PASS            = 0,  /**< 通过：电流响应在合理区间 */
    ZC_BL_MOTOR_SELFTEST_FAIL_NOT_INIT   = 1,  /**< 未调用 zc_bl_motor_init() */
    ZC_BL_MOTOR_SELFTEST_FAIL_FAULT_PIN  = 2,  /**< 使能前故障引脚已处于触发状态（驱动器本身故障或接线错误） */
    ZC_BL_MOTOR_SELFTEST_FAIL_TRIPPED    = 3,  /**< 启动/稳态阶段过程中故障引脚触发 */
    ZC_BL_MOTOR_SELFTEST_FAIL_NO_CURRENT = 4,  /**< 稳态电流低于下限（电机未接好/堵转/开路） */
    ZC_BL_MOTOR_SELFTEST_FAIL_OVERCURRENT= 5,  /**< 稳态电流高于上限（短路或参数错误） */
} zc_bl_motor_selftest_code_t;

/**
 * @brief 自检参数
 *
 * 判定阈值与耗时参数均由项目集成层（board_config.h）按具体电机规格填写，
 * 模块内部不内置任何默认阈值。
 */
typedef struct {
    uint32_t startup_step_count;   /**< 启动阶段调用 zc_bl_motor_step() 的次数（开环加速步数） */
    uint32_t settle_sample_count;  /**< 稳态窗口内的采样次数，用于对 |Ia| 取平均 */
    int32_t  min_current_ma;       /**< 稳态平均电流下限（mA），低于此值判定 NO_CURRENT */
    int32_t  max_current_ma;       /**< 稳态平均电流上限（mA），高于此值判定 OVERCURRENT */
    void (*step_delay)(void);      /**< 每次 step 之间的延时回调，由集成层提供（通常是 zc_delay_ms 的薄封装），传 NULL 则不延时 */
} zc_bl_motor_selftest_cfg_t;

/**
 * @brief 自检报告
 */
typedef struct {
    zc_bl_motor_selftest_code_t code;        /**< 判定结果码 */
    int32_t  avg_current_ma;                  /**< 稳态窗口内的平均电流绝对值（mA） */
    uint32_t executed_steps;                  /**< 实际执行的启动步数（提前中止时小于配置值） */
} zc_bl_motor_selftest_report_t;

/**
 * @brief 执行一次完整电机自检（阻塞式）
 *
 * 流程：读故障引脚预检 -> 使能驱动器 -> 开环加速若干步（期间持续监测故障
 * 引脚）-> 稳态窗口内多次采样电流求平均 -> 与阈值比较判定 -> 无论结果如何，
 * 最终都会关闭驱动器输出（安全关断），不会让电机停留在通电状态。
 *
 * 局限（必须让调用方知道）：本函数用软件循环驱动 zc_bl_motor_step()
 * 前进，不是硬件定时器/ADC 中断同步的实时闭环控制，是一个"测试激励发生
 * 器"，用于验证电机有没有电流响应、驱动器和故障引脚是否正常，不是量产级
 * 调速控制器。
 *
 * @param[in]  cfg    自检参数
 * @param[out] report 输出自检报告
 * @return 0 成功执行（report->code 里看具体是否通过），-1 参数无效或未初始化
 */
int zc_bl_motor_self_test(const zc_bl_motor_selftest_cfg_t *cfg,
                          zc_bl_motor_selftest_report_t *report);

#endif /* __ZC_BL_MOTOR_COMP_H */
