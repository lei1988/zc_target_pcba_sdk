/**
 * @file    zc_buzzer_comp.c
 * @brief   蜂鸣器测试组件实现
 *
 * 纯软件逻辑：通过 zc_gpio_api.h / zc_pwm_api.h / zc_adc_api.h 访问硬件，
 * 不依赖具体芯片。有源蜂鸣器走 GPIO 电平直驱，无源蜂鸣器走 PWM 方波驱动；
 * 可选 ADC 采样驱动回路电流做开路/短路判定。
 */
#include "zc_buzzer_comp.h"
#include "zc_gpio_api.h"
#include "zc_pwm_api.h"
#include "zc_adc_api.h"
#include "zc_timer_api.h"
#include <string.h>

static zc_buzzer_cfg_t s_cfg;
static uint8_t         s_inited;

int zc_buzzer_init(const zc_buzzer_cfg_t *cfg)
{
    if (!cfg) return -1;
    if (cfg->type != ZC_BUZZER_TYPE_ACTIVE && cfg->type != ZC_BUZZER_TYPE_PASSIVE) {
        return -1;
    }
    if (cfg->type == ZC_BUZZER_TYPE_PASSIVE &&
        (cfg->pwm_freq_hz == 0 || cfg->pwm_duty_pct > 100)) {
        return -1;
    }

    s_cfg = *cfg;

    /* 使能脚先配置并保持关闭 */
    if (s_cfg.en_pin) {
        zc_gpio_init(s_cfg.en_pin, ZC_GPIO_MODE_OUT_PP, ZC_GPIO_PULL_NONE, ZC_GPIO_SPEED_HIGH);
        zc_gpio_write(s_cfg.en_pin, 0);
    }

    if (s_cfg.type == ZC_BUZZER_TYPE_ACTIVE) {
        /* 有源：GPIO 输出，先置于非发声电平 */
        zc_gpio_init(s_cfg.gpio_pin, ZC_GPIO_MODE_OUT_PP, ZC_GPIO_PULL_NONE, ZC_GPIO_SPEED_HIGH);
        zc_gpio_write(s_cfg.gpio_pin, (uint8_t)!s_cfg.active_level);
    } else {
        /* 无源：PWM 方波 */
        zc_pwm_cfg_t pwm = {0};
        pwm.timer_id = s_cfg.pwm_timer;
        pwm.channel  = s_cfg.pwm_channel;
        pwm.freq_hz  = s_cfg.pwm_freq_hz;
        pwm.duty_pct = s_cfg.pwm_duty_pct;
        zc_pwm_init(&pwm);
    }

    /* 可选：驱动回路电流采样 */
    if (s_cfg.adc_shunt_mohm != 0 && s_cfg.adc_id != 0) {
        zc_adc_cfg_t adc = {0};
        adc.id         = s_cfg.adc_id;
        adc.channel    = s_cfg.adc_ch;
        adc.vref_mv    = s_cfg.adc_vref_mv;
        adc.sampletime = ZC_ADC_SAMPLETIME_144;
        zc_adc_init(&adc);
    }

    s_inited = 1;
    return 0;
}

int zc_buzzer_enable(void)
{
    if (!s_inited) return -1;

    if (s_cfg.en_pin) {
        zc_gpio_write(s_cfg.en_pin, 1);
    }

    if (s_cfg.type == ZC_BUZZER_TYPE_ACTIVE) {
        zc_gpio_write(s_cfg.gpio_pin, s_cfg.active_level);
    } else {
        zc_pwm_start(s_cfg.pwm_timer, s_cfg.pwm_channel);
    }
    return 0;
}

int zc_buzzer_disable(void)
{
    if (!s_inited) return -1;

    if (s_cfg.type == ZC_BUZZER_TYPE_ACTIVE) {
        zc_gpio_write(s_cfg.gpio_pin, (uint8_t)!s_cfg.active_level);
    } else {
        zc_pwm_stop(s_cfg.pwm_timer, s_cfg.pwm_channel);
    }

    if (s_cfg.en_pin) {
        zc_gpio_write(s_cfg.en_pin, 0);
    }
    return 0;
}

int zc_buzzer_self_test(const zc_buzzer_selftest_cfg_t *cfg,
                        zc_buzzer_selftest_report_t *rep)
{
    if (!cfg || !rep) return -1;

    memset(rep, 0, sizeof(*rep));

    /* 步骤 1：预检 */
    rep->step = ZC_BUZZER_STEP_CHECK;
    if (!s_inited) {
        rep->code = ZC_BUZZER_SELFTEST_FAIL_NOT_INIT;
        return 0;
    }

    /* 步骤 2：驱动发声 */
    rep->step = ZC_BUZZER_STEP_DRIVE;
    zc_buzzer_enable();
    zc_delay_ms(cfg->drive_ms);

    /* 步骤 3：判定（可选电流采样判定开路/短路） */
    rep->step = ZC_BUZZER_STEP_JUDGE;
    if (s_cfg.adc_shunt_mohm != 0 && s_cfg.adc_id != 0) {
        uint32_t mv = 0;
        zc_adc_sample_mv(s_cfg.adc_id, s_cfg.adc_ch, &mv);
        rep->drive_ma = (int32_t)((mv * 1000u) / s_cfg.adc_shunt_mohm);

        if (rep->drive_ma < s_cfg.min_ma) {
            rep->code = ZC_BUZZER_SELFTEST_FAIL_OPEN;
        } else if (rep->drive_ma > s_cfg.max_ma) {
            rep->code = ZC_BUZZER_SELFTEST_FAIL_SHORT;
        } else {
            rep->code = ZC_BUZZER_SELFTEST_PASS;
        }
    } else {
        /* 无电流采样时，只验证驱动流程可执行，声学判定由治具侧完成 */
        rep->code = ZC_BUZZER_SELFTEST_PASS;
    }

    /* 步骤 4：无论结果如何，最终关闭输出（安全关断） */
    zc_buzzer_disable();
    rep->drive_ms = cfg->drive_ms;
    rep->step = ZC_BUZZER_STEP_DONE;

    return 0;
}

