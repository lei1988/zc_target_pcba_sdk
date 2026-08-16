#include "zc_pwm_api.h"
#include "tm4c12x_hal_conf.h"
#include <string.h>

#ifdef BSP_USING_PWM

/* TM4C12x PWM 模块时钟 = 系统时钟 */
#define PWM_CLK_HZ  SysCtlClockGet()

#define PWM_INST_MAX  1   /* TM4C12x 通常只有一个 PWM 模块 */

/* TM4C12x PWM 基址映射表 */
static uint32_t const s_pwm_map[] = {
    PWM0_BASE,
};

/* PWM 发生器编号（0~2，每个模块有 3 个发生器）*/
#define PWM_GEN_MAX  3

/* PWM 输出引脚映射（发生器 0: PWM0/PWM1, 发生器 1: PWM2/PWM3, 发生器 2: PWM4/PWM5）*/
static const uint32_t s_gen_map[] = {
    PWM_GEN_0,
    PWM_GEN_1,
    PWM_GEN_2,
};

/* PWM 输出位掩码 */
static const uint32_t s_outbit_map[] = {
    PWM_OUT_0,   /* channel 1 */
    PWM_OUT_1,   /* channel 2 */
    PWM_OUT_2,   /* channel 3 */
    PWM_OUT_3,   /* channel 4 */
    PWM_OUT_4,   /* channel 5 */
    PWM_OUT_5,   /* channel 6 */
};

static void pwm_clk_enable(uint8_t id)
{
    switch (id) {
    case 1: SysCtlPeripheralEnable(SYSCTL_PERIPH_PWM0); break;
    default: break;
    }
}

int zc_pwm_init(const zc_pwm_cfg_t *cfg)
{
    if (!cfg || cfg->timer_id < 1 || cfg->timer_id > PWM_INST_MAX) return -1;
    if (cfg->channel < 1 || cfg->channel > 6) return -1;

    pwm_clk_enable(cfg->timer_id);

    uint32_t ui32Base = s_pwm_map[cfg->timer_id - 1];
    uint32_t ui32Gen  = s_gen_map[(cfg->channel - 1) / 2];
    uint32_t ui32Out  = s_outbit_map[cfg->channel - 1];

    /* 计算 PWM 周期（系统时钟 / 频率）*/
    uint32_t ui32Period = (PWM_CLK_HZ / cfg->freq_hz) - 1;

    /* 配置 PWM 发生器：向下计数、同步模式 */
    PWMGenConfigure(ui32Base, ui32Gen,
                    PWM_GEN_MODE_DOWN | PWM_GEN_MODE_NO_SYNC);

    /* 设置 PWM 周期 */
    PWMGenPeriodSet(ui32Base, ui32Gen, ui32Period);

    /* 设置 PWM 脉冲宽度（占空比）*/
    uint32_t ui32Pulse = (ui32Period + 1) * cfg->duty_pct / 100;
    PWMPulseWidthSet(ui32Base, ui32Out, ui32Pulse);

    /* 使能 PWM 输出引脚 */
    PWMOutputState(ui32Base, ui32Out, true);

    /* 使能 PWM 发生器 */
    PWMGenEnable(ui32Base, ui32Gen);

    return 0;
}

int zc_pwm_deinit(uint8_t timer_id, uint8_t channel)
{
    if (timer_id < 1 || timer_id > PWM_INST_MAX || channel < 1 || channel > 6) return -1;

    uint32_t ui32Base = s_pwm_map[timer_id - 1];
    uint32_t ui32Gen  = s_gen_map[(channel - 1) / 2];
    uint32_t ui32Out  = s_outbit_map[channel - 1];

    /* 停止 PWM 输出 */
    PWMOutputState(ui32Base, ui32Out, false);

    /* 禁用 PWM 发生器 */
    PWMGenDisable(ui32Base, ui32Gen);

    return 0;
}

int zc_pwm_start(uint8_t timer_id, uint8_t channel)
{
    if (timer_id < 1 || timer_id > PWM_INST_MAX || channel < 1 || channel > 6) return -1;

    uint32_t ui32Base = s_pwm_map[timer_id - 1];
    uint32_t ui32Gen  = s_gen_map[(channel - 1) / 2];
    uint32_t ui32Out  = s_outbit_map[channel - 1];

    /* 使能 PWM 输出 */
    PWMOutputState(ui32Base, ui32Out, true);

    /* 使能 PWM 发生器 */
    PWMGenEnable(ui32Base, ui32Gen);

    return 0;
}

int zc_pwm_stop(uint8_t timer_id, uint8_t channel)
{
    if (timer_id < 1 || timer_id > PWM_INST_MAX || channel < 1 || channel > 6) return -1;

    uint32_t ui32Base = s_pwm_map[timer_id - 1];
    uint32_t ui32Gen  = s_gen_map[(channel - 1) / 2];
    uint32_t ui32Out  = s_outbit_map[channel - 1];

    /* 禁用 PWM 输出 */
    PWMOutputState(ui32Base, ui32Out, false);

    /* 禁用 PWM 发生器 */
    PWMGenDisable(ui32Base, ui32Gen);

    return 0;
}

int zc_pwm_set_freq(uint8_t timer_id, uint8_t channel, uint32_t freq_hz)
{
    if (timer_id < 1 || timer_id > PWM_INST_MAX || channel < 1 || channel > 6) return -1;

    uint32_t ui32Base = s_pwm_map[timer_id - 1];
    uint32_t ui32Gen  = s_gen_map[(channel - 1) / 2];

    /* 重新计算并设置周期 */
    uint32_t ui32Period = (PWM_CLK_HZ / freq_hz) - 1;
    PWMGenPeriodSet(ui32Base, ui32Gen, ui32Period);

    return 0;
}

int zc_pwm_set_duty(uint8_t timer_id, uint8_t channel, uint8_t duty_pct)
{
    if (timer_id < 1 || timer_id > PWM_INST_MAX || channel < 1 || channel > 6) return -1;

    uint32_t ui32Base = s_pwm_map[timer_id - 1];
    uint32_t ui32Gen  = s_gen_map[(channel - 1) / 2];
    uint32_t ui32Out  = s_outbit_map[channel - 1];

    /* 获取当前周期值 */
    uint32_t ui32Period = PWMGenPeriodGet(ui32Base, ui32Gen);

    /* 计算并设置脉冲宽度 */
    uint32_t ui32Pulse = (ui32Period + 1) * duty_pct / 100;
    PWMPulseWidthSet(ui32Base, ui32Out, ui32Pulse);

    return 0;
}

#endif /* BSP_USING_PWM */
