/**
 * @file    zc_wireless_charge_comp.c
 * @brief   无线充电测试组件实现（B 类执行器模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：PWM 驱动输出 + 可选 ADC 回采电流判定开路/短路，末尾安全关断。
 */
#include "zc_wireless_charge_comp.h"
#include "zc_pwm_api.h"
#include "zc_gpio_api.h"
#include "zc_adc_api.h"
#include "zc_timer_api.h"
#include <string.h>

static zc_wireless_charge_cfg_t s_cfg;
static uint8_t   s_inited;

int zc_wireless_charge_init(const zc_wireless_charge_cfg_t *cfg)
{
    if (!cfg) return -1;
    if (cfg->pwm_freq_hz == 0 || cfg->pwm_duty_pct > 100) return -1;

    s_cfg = *cfg;

    if (s_cfg.en_pin) {
        zc_gpio_init(s_cfg.en_pin, ZC_GPIO_MODE_OUT_PP, ZC_GPIO_PULL_NONE, ZC_GPIO_SPEED_HIGH);
        zc_gpio_write(s_cfg.en_pin, 0);
    }
    zc_pwm_cfg_t pwm = {0};
    pwm.timer_id = s_cfg.pwm_timer; pwm.channel = s_cfg.pwm_channel;
    pwm.freq_hz = s_cfg.pwm_freq_hz; pwm.duty_pct = s_cfg.pwm_duty_pct;
    if (zc_pwm_init(&pwm) != 0) return -1;

    if (s_cfg.adc_shunt_mohm != 0 && s_cfg.adc_id != 0) {
        zc_adc_cfg_t a = {0};
        a.id = s_cfg.adc_id; a.channel = s_cfg.adc_ch; a.vref_mv = s_cfg.adc_vref_mv;
        a.sampletime = ZC_ADC_SAMPLETIME_144;
        zc_adc_init(&a);
    }

    s_inited = 1;
    return 0;
}

int zc_wireless_charge_enable(void)
{
    if (!s_inited) return -1;
    if (s_cfg.en_pin) zc_gpio_write(s_cfg.en_pin, 1);
    return zc_pwm_start(s_cfg.pwm_timer, s_cfg.pwm_channel);
}

int zc_wireless_charge_disable(void)
{
    if (!s_inited) return -1;
    zc_pwm_stop(s_cfg.pwm_timer, s_cfg.pwm_channel);
    if (s_cfg.en_pin) zc_gpio_write(s_cfg.en_pin, 0);
    return 0;
}

int zc_wireless_charge_self_test(const zc_wireless_charge_selftest_cfg_t *cfg, zc_wireless_charge_selftest_report_t *rep)
{
    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = ZC_WIRELESS_CHARGE_STEP_CHECK;
    if (!s_inited) { rep->code = ZC_WIRELESS_CHARGE_SELFTEST_FAIL_NOT_INIT; return 0; }

    rep->step = ZC_WIRELESS_CHARGE_STEP_DRIVE;
    zc_wireless_charge_enable();
    zc_delay_ms(cfg->drive_ms);

    rep->step = ZC_WIRELESS_CHARGE_STEP_JUDGE;
    if (s_cfg.adc_shunt_mohm != 0 && s_cfg.adc_id != 0) {
        uint32_t mv = 0;
        zc_adc_sample_mv(s_cfg.adc_id, s_cfg.adc_ch, &mv);
        rep->drive_ma = (int32_t)((mv * 1000u) / s_cfg.adc_shunt_mohm);
        if (rep->drive_ma < s_cfg.min_ma)      rep->code = ZC_WIRELESS_CHARGE_SELFTEST_FAIL_OPEN;
        else if (rep->drive_ma > s_cfg.max_ma) rep->code = ZC_WIRELESS_CHARGE_SELFTEST_FAIL_SHORT;
        else                                   rep->code = ZC_WIRELESS_CHARGE_SELFTEST_PASS;
    } else {
        rep->code = ZC_WIRELESS_CHARGE_SELFTEST_PASS;
    }

    zc_wireless_charge_disable();
    rep->drive_ms = cfg->drive_ms;
    rep->step = ZC_WIRELESS_CHARGE_STEP_DONE;
    return 0;
}
