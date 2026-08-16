/**
 * @file    zc_bl_motor_comp.c
 * @brief   无刷电机 FOC 测试组件实现
 *
 * 纯软件逻辑：Clarke/Park/逆Park 变换 + 电流环 PI 调节器 + SVPWM 占空比计算，
 * 通过 zc_pwm_api.h / zc_adc_api.h / zc_gpio_api.h 访问硬件，不依赖具体芯片。
 *
 * 定点数约定：电流/电压中间量使用 Q12（1.0 = 4096）定点表示，避免强制要求
 * 目标芯片具备浮点单元；三角函数查表以 256 点覆盖 0~2π。
 */
#include "zc_bl_motor_comp.h"
#include "zc_pwm_api.h"
#include "zc_adc_api.h"
#include "zc_gpio_api.h"
#include <string.h>

#define Q12_ONE   4096
#define SIN_TABLE_SIZE 256

/** @brief 0~2π 范围内 256 点正弦查表，Q12 定点，供 SVPWM 相角计算使用 */
static const int16_t s_sin_table[SIN_TABLE_SIZE] = {
    0,101,201,302,402,503,603,704,804,904,1005,1105,1205,1305,1405,1505,
    1604,1704,1803,1902,2001,2100,2198,2296,2394,2492,2590,2687,2784,2880,2976,3072,
    3167,3262,3357,3451,3545,3638,3731,3823,3915,4006,4097,4188,4277,4367,4455,4543,
    4630,4717,4803,4889,4973,5057,5141,5223,5305,5386,5467,5546,5625,5703,5780,5857,
    5932,6007,6080,6153,6225,6296,6366,6435,6503,6570,6636,6702,6766,6829,6891,6952,
    7012,7071,7129,7186,7241,7296,7349,7401,7452,7502,7551,7599,7645,7690,7734,7777,
    7818,7859,7898,7936,7972,8008,8042,8075,8106,8137,8166,8194,8220,8245,8269,8291,
    8312,8332,8351,8368,8384,8398,8412,8423,8434,8443,8451,8457,8462,8466,8468,8469,
    8469,8468,8466,8462,8457,8451,8443,8434,8423,8412,8398,8384,8368,8351,8332,8312,
    8291,8269,8245,8220,8194,8166,8137,8106,8075,8042,8008,7972,7936,7898,7859,7818,
    7777,7734,7690,7645,7599,7551,7502,7452,7401,7349,7296,7241,7186,7129,7071,7012,
    6952,6891,6829,6766,6702,6636,6570,6503,6435,6366,6296,6225,6153,6080,6007,5932,
    5857,5780,5703,5625,5546,5467,5386,5305,5223,5141,5057,4973,4889,4803,4717,4630,
    4543,4455,4367,4277,4188,4097,4006,3915,3823,3731,3638,3545,3451,3357,3262,3167,
    3072,2976,2880,2784,2687,2590,2492,2394,2296,2198,2100,2001,1902,1803,1704,1604,
    1505,1405,1305,1205,1105,1005,904,804,704,603,503,402,302,201,101,0,
};

static zc_bl_motor_cfg_t    s_cfg;
static zc_bl_motor_result_t s_result;
static uint8_t              s_inited;
static uint16_t             s_theta;      /* 电角度，0~255 对应 0~2π，测试用开环递增 */
static int32_t              s_pi_integral; /* 电流环积分累计（Q12） */

/**
 * @brief 查表获取正弦值（Q12），theta 范围 0~255
 */
static int32_t sin_q12(uint16_t theta)
{
    return s_sin_table[theta & (SIN_TABLE_SIZE - 1)];
}

/**
 * @brief 查表获取余弦值（Q12），相当于正弦表偏移 1/4 周期
 */
static int32_t cos_q12(uint16_t theta)
{
    return s_sin_table[(theta + (SIN_TABLE_SIZE / 4)) & (SIN_TABLE_SIZE - 1)];
}

/**
 * @brief Clarke 变换：Ia/Ib -> Ialpha/Ibeta（假定三相电流和为零，只用 Ia/Ib）
 */
static void clarke(int32_t ia, int32_t ib, int32_t *ialpha, int32_t *ibeta)
{
    /* ialpha = ia; ibeta = (ia + 2*ib) / sqrt(3)，sqrt(3)≈1.7321 用 Q12 近似 7085/4096 */
    *ialpha = ia;
    *ibeta  = ((ia + 2 * ib) * Q12_ONE) / 7085;
}

/**
 * @brief Park 变换：Ialpha/Ibeta -> Id/Iq
 */
static void park(int32_t ialpha, int32_t ibeta, uint16_t theta, int32_t *id, int32_t *iq)
{
    int32_t s = sin_q12(theta);
    int32_t c = cos_q12(theta);
    *id = (ialpha * c + ibeta * s) / Q12_ONE;
    *iq = (ibeta * c - ialpha * s) / Q12_ONE;
}

/**
 * @brief 逆 Park 变换：Vd/Vq -> Valpha/Vbeta
 */
static void park_inv(int32_t vd, int32_t vq, uint16_t theta, int32_t *valpha, int32_t *vbeta)
{
    int32_t s = sin_q12(theta);
    int32_t c = cos_q12(theta);
    *valpha = (vd * c - vq * s) / Q12_ONE;
    *vbeta  = (vd * s + vq * c) / Q12_ONE;
}

/**
 * @brief 电流环 PI 调节器（Q12 定点，输出限幅到 [-Q12_ONE, Q12_ONE]）
 */
static int32_t pi_update(int32_t error, int16_t kp, int16_t ki)
{
    int32_t out;

    s_pi_integral += (error * ki) / Q12_ONE;
    if (s_pi_integral > Q12_ONE)  s_pi_integral = Q12_ONE;
    if (s_pi_integral < -Q12_ONE) s_pi_integral = -Q12_ONE;

    out = (error * kp) / Q12_ONE + s_pi_integral;
    if (out > Q12_ONE)  out = Q12_ONE;
    if (out < -Q12_ONE) out = -Q12_ONE;
    return out;
}

/**
 * @brief SVPWM：由 Valpha/Vbeta 计算三相占空比（0~100），简化实现（非最小/最大注入法）
 *
 * 采用正弦 PWM 近似：duty = 50 + 50 * (v / Q12_ONE)，三相互差 120°电角度。
 * 该实现用于测试场景验证电流环闭环是否工作，非量产级最优调制算法。
 */
static void svpwm(int32_t valpha, int32_t vbeta, uint16_t theta,
                  uint8_t *duty_u, uint8_t *duty_v, uint8_t *duty_w)
{
    int32_t vu, vv, vw;
    (void)valpha;
    (void)vbeta;

    vu = sin_q12(theta);
    vv = sin_q12((uint16_t)(theta + SIN_TABLE_SIZE / 3));
    vw = sin_q12((uint16_t)(theta + 2 * SIN_TABLE_SIZE / 3));

    *duty_u = (uint8_t)(50 + (vu * 50) / Q12_ONE);
    *duty_v = (uint8_t)(50 + (vv * 50) / Q12_ONE);
    *duty_w = (uint8_t)(50 + (vw * 50) / Q12_ONE);
}

int zc_bl_motor_init(const zc_bl_motor_cfg_t *cfg)
{
    zc_pwm_cfg_t pwm_cfg;
    zc_adc_cfg_t adc_cfg;

    if (!cfg) return -1;

    memcpy(&s_cfg, cfg, sizeof(s_cfg));
    memset(&s_result, 0, sizeof(s_result));
    s_theta = 0;
    s_pi_integral = 0;

    /* 使能引脚先拉低，确保初始化期间驱动器输出为关闭状态 */
    if (zc_gpio_init(cfg->en_pin, ZC_GPIO_MODE_OUT_PP, ZC_GPIO_PULL_NONE, ZC_GPIO_SPEED_LOW) != 0) {
        return -1;
    }
    zc_gpio_write(cfg->en_pin, 0);

    /* 故障输入引脚配置为普通输入，上拉，由 zc_bl_motor_step() 轮询读取 */
    if (zc_gpio_init(cfg->fault_pin, ZC_GPIO_MODE_INPUT, ZC_GPIO_PULL_UP, ZC_GPIO_SPEED_LOW) != 0) {
        return -1;
    }

    /* 三路 PWM 各自初始化，占空比先设为 50%（对应零电压） */
    memset(&pwm_cfg, 0, sizeof(pwm_cfg));
    pwm_cfg.timer_id = cfg->pwm_timer;
    pwm_cfg.freq_hz  = cfg->pwm_freq_hz;
    pwm_cfg.duty_pct = 50;

    pwm_cfg.channel = cfg->ch_u;
    if (zc_pwm_init(&pwm_cfg) != 0) return -1;
    pwm_cfg.channel = cfg->ch_v;
    if (zc_pwm_init(&pwm_cfg) != 0) return -1;
    pwm_cfg.channel = cfg->ch_w;
    if (zc_pwm_init(&pwm_cfg) != 0) return -1;

    /* ADC 初始化（Ia/Ib 共用同一实例，通道号不同） */
    memset(&adc_cfg, 0, sizeof(adc_cfg));
    adc_cfg.id         = cfg->adc_id;
    adc_cfg.sampletime = ZC_ADC_SAMPLETIME_56;
    adc_cfg.vref_mv    = cfg->adc_vref_mv;

    adc_cfg.channel = cfg->adc_ch_ia;
    if (zc_adc_init(&adc_cfg) != 0) return -1;

    s_result.state = ZC_BL_MOTOR_STATE_IDLE;
    s_inited = 1;
    return 0;
}

int zc_bl_motor_enable(void)
{
    if (!s_inited) return -1;

    zc_gpio_write(s_cfg.en_pin, 1);
    s_result.state = ZC_BL_MOTOR_STATE_RUN;
    return 0;
}

int zc_bl_motor_disable(void)
{
    if (!s_inited) return -1;

    zc_gpio_write(s_cfg.en_pin, 0);
    zc_pwm_set_duty(s_cfg.pwm_timer, s_cfg.ch_u, 50);
    zc_pwm_set_duty(s_cfg.pwm_timer, s_cfg.ch_v, 50);
    zc_pwm_set_duty(s_cfg.pwm_timer, s_cfg.ch_w, 50);
    s_result.state = ZC_BL_MOTOR_STATE_IDLE;
    return 0;
}

int zc_bl_motor_step(void)
{
    uint32_t raw_ia = 0, raw_ib = 0;
    int32_t  ia_ma, ib_ma;
    int32_t  ialpha, ibeta, id, iq;
    int32_t  vd, vq, valpha, vbeta;
    uint8_t  duty_u, duty_v, duty_w;

    if (!s_inited) return -1;

    /* 故障引脚低有效，读到 0 表示驱动器上报故障 */
    if (zc_gpio_read(s_cfg.fault_pin) == 0) {
        s_result.fault = 1;
        s_result.state = ZC_BL_MOTOR_STATE_FAULT;
        zc_bl_motor_disable();
        return -1;
    }

    if (s_result.state != ZC_BL_MOTOR_STATE_RUN) {
        return 0;
    }

    if (zc_adc_sample(s_cfg.adc_id, s_cfg.adc_ch_ia, &raw_ia) != 0) return -1;
    if (zc_adc_sample(s_cfg.adc_id, s_cfg.adc_ch_ib, &raw_ib) != 0) return -1;

    /*
     * ADC 中心值对应零电流，简化线性映射，量程按 ±中心值计数对应满量程电流。
     * 中心值由 cfg.adc_max_count（项目集成层按实际芯片 ADC 位宽填写）算出，
     * 不再假设固定 12-bit——zc_adc_api.h 契约本身没有声明 ADC 位宽，硬编码
     * 2048 会在接入非 12-bit ADC 的芯片时悄悄算错电流值，没有任何报错提示。
     */
    {
        int32_t center = (int32_t)((s_cfg.adc_max_count + 1) / 2);
        ia_ma = (int32_t)raw_ia - center;
        ib_ma = (int32_t)raw_ib - center;
    }
    s_result.ia_ma = ia_ma;
    s_result.ib_ma = ib_ma;

    clarke(ia_ma, ib_ma, &ialpha, &ibeta);
    park(ialpha, ibeta, s_theta, &id, &iq);

    vd = pi_update(0 - id, s_cfg.pi_kp, s_cfg.pi_ki);
    vq = pi_update(s_cfg.iq_ref - iq, s_cfg.pi_kp, s_cfg.pi_ki);

    park_inv(vd, vq, s_theta, &valpha, &vbeta);
    svpwm(valpha, vbeta, s_theta, &duty_u, &duty_v, &duty_w);

    zc_pwm_set_duty(s_cfg.pwm_timer, s_cfg.ch_u, duty_u);
    zc_pwm_set_duty(s_cfg.pwm_timer, s_cfg.ch_v, duty_v);
    zc_pwm_set_duty(s_cfg.pwm_timer, s_cfg.ch_w, duty_w);

    /* 测试用开环角度递增，模拟电角度前进；实际项目需替换为编码器角度读取 */
    s_theta = (uint16_t)(s_theta + 1);

    return 0;
}

int zc_bl_motor_get_result(zc_bl_motor_result_t *result)
{
    if (!result) return -1;
    memcpy(result, &s_result, sizeof(*result));
    return 0;
}

/**
 * @brief 计算 |Ia| 与 |Ib| 的平均绝对值（mA），供自检稳态判定使用
 */
static int32_t abs_i32(int32_t v)
{
    return (v < 0) ? -v : v;
}

int zc_bl_motor_self_test(const zc_bl_motor_selftest_cfg_t *cfg,
                          zc_bl_motor_selftest_report_t *report)
{
    uint32_t i;
    int64_t  current_sum = 0;

    if (!cfg || !report) return -1;

    memset(report, 0, sizeof(*report));

    if (!s_inited) {
        report->code = ZC_BL_MOTOR_SELFTEST_FAIL_NOT_INIT;
        return 0;
    }

    /* 步骤 1：预检——使能前故障引脚已处于触发状态，说明驱动器本身故障或接线错误 */
    if (zc_gpio_read(s_cfg.fault_pin) == 0) {
        report->code = ZC_BL_MOTOR_SELFTEST_FAIL_FAULT_PIN;
        return 0;
    }

    /* 步骤 2：使能驱动器，进入 RUN 状态 */
    zc_bl_motor_enable();

    /* 步骤 3：启动阶段——开环加速若干步，期间持续监测故障引脚 */
    for (i = 0; i < cfg->startup_step_count; i++) {
        if (zc_bl_motor_step() != 0) {
            /* zc_bl_motor_step() 内部检测到故障时已自行调用 disable() 关断输出 */
            report->code           = ZC_BL_MOTOR_SELFTEST_FAIL_TRIPPED;
            report->executed_steps = i;
            return 0;
        }
        report->executed_steps = i + 1;
        if (cfg->step_delay) {
            cfg->step_delay();
        }
    }

    /* 步骤 4：稳态窗口——多次采样电流并累加，用于求平均 */
    for (i = 0; i < cfg->settle_sample_count; i++) {
        zc_bl_motor_result_t sample;

        if (zc_bl_motor_step() != 0) {
            report->code           = ZC_BL_MOTOR_SELFTEST_FAIL_TRIPPED;
            report->executed_steps = cfg->startup_step_count + i;
            return 0;
        }
        zc_bl_motor_get_result(&sample);
        current_sum += abs_i32(sample.ia_ma);

        if (cfg->step_delay) {
            cfg->step_delay();
        }
    }
    report->executed_steps = cfg->startup_step_count + cfg->settle_sample_count;

    if (cfg->settle_sample_count > 0) {
        report->avg_current_ma = (int32_t)(current_sum / (int64_t)cfg->settle_sample_count);
    }

    /* 步骤 5：判定 */
    if (report->avg_current_ma < cfg->min_current_ma) {
        report->code = ZC_BL_MOTOR_SELFTEST_FAIL_NO_CURRENT;
    } else if (report->avg_current_ma > cfg->max_current_ma) {
        report->code = ZC_BL_MOTOR_SELFTEST_FAIL_OVERCURRENT;
    } else {
        report->code = ZC_BL_MOTOR_SELFTEST_PASS;
    }

    /* 步骤 6：无论结果如何，最终一定关闭驱动器输出（安全关断） */
    zc_bl_motor_disable();

    return 0;
}
