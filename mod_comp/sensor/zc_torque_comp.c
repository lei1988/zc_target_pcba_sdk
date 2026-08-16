/**
 * @file    zc_torque_comp.c
 * @brief   力矩/踏频传感器测试组件实现（A 类传感器模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：通过契约访问硬件，采样多帧取均值后与 min/max 阈值比较判定。
 * 具体器件的量程/换算公式请在此基础上按规格书精修。
 */
#include "zc_torque_comp.h"
#include "zc_adc_api.h"
#include "zc_timer_api.h"
#include <string.h>

static zc_torque_cfg_t s_cfg;
static uint8_t   s_inited;

int zc_torque_init(const zc_torque_cfg_t *cfg)
{
    if (!cfg) return -1;
    s_cfg = *cfg;
    zc_adc_cfg_t a = {0}; a.id = cfg->adc_id; a.channel = cfg->adc_ch;
    a.vref_mv = cfg->adc_vref_mv; a.sampletime = ZC_ADC_SAMPLETIME_144;
    if (zc_adc_init(&a) != 0) return -1;
    s_inited = 1;
    return 0;
}

int zc_torque_read(int32_t *value)
{
    if (!s_inited || !value) return -1;
    uint32_t mv = 0;
    if (zc_adc_sample_mv(s_cfg.adc_id, s_cfg.adc_ch, &mv) != 0) return -1;
    *value = (int32_t)mv;
    return 0;
}

int zc_torque_self_test(const zc_torque_selftest_cfg_t *cfg, zc_torque_selftest_report_t *rep)
{
    int64_t sum = 0; int32_t peak = 0; uint32_t i; uint32_t n;

    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = ZC_TORQUE_STEP_CHECK;
    if (!s_inited) { rep->code = ZC_TORQUE_SELFTEST_FAIL_NOT_INIT; return 0; }

    n = cfg->sample_count ? cfg->sample_count : 1;
    rep->step = ZC_TORQUE_STEP_SAMPLE;
    for (i = 0; i < n; i++) {
        int32_t v = 0;
        if (zc_torque_read(&v) != 0) { rep->code = ZC_TORQUE_SELFTEST_FAIL_COMM; return 0; }
        sum += v;
        if (v < 0) v = -v;
        if (v > peak) peak = v;
    }
    rep->value = (int32_t)(sum / (int64_t)n);
    rep->peak  = peak;

    rep->step = ZC_TORQUE_STEP_JUDGE;
    if (rep->value < cfg->min_value)      rep->code = ZC_TORQUE_SELFTEST_FAIL_NO_SIGNAL;
    else if (rep->value > cfg->max_value) rep->code = ZC_TORQUE_SELFTEST_FAIL_OVERLOAD;
    else                                  rep->code = ZC_TORQUE_SELFTEST_PASS;

    rep->step = ZC_TORQUE_STEP_DONE;
    return 0;
}
