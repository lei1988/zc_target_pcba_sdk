/**
 * @file    zc_pwm_comp.c
 * @brief   PWM测试组件实现（C 类接口模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：对接口做基础自检（回环/扫描/读写/连接检测），具体协议请精修。
 */
#include "zc_pwm_comp.h"
#include "zc_pwm_api.h"
#include <string.h>

int zc_pwm_selftest(const zc_pwm_selftest_cfg_t *cfg, zc_pwm_selftest_report_t *rep)
{
    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = ZC_PWM_STEP_CHECK;
    rep->step = ZC_PWM_STEP_RUN;
    zc_pwm_cfg_t pw = {0}; pw.timer_id = cfg->id; pw.channel = cfg->ch;
    pw.freq_hz = cfg->freq_hz; pw.duty_pct = cfg->duty_pct;
    if (zc_pwm_init(&pw) != 0) { rep->code = ZC_PWM_SELFTEST_FAIL_COMM; return 0; }
    zc_pwm_start(cfg->id, cfg->ch);
    zc_pwm_stop(cfg->id, cfg->ch);
    rep->value = 1;
    rep->code = ZC_PWM_SELFTEST_PASS;

    rep->step = ZC_PWM_STEP_DONE;
    return 0;
}
