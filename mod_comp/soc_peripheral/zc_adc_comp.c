/**
 * @file    zc_adc_comp.c
 * @brief   ADC测试组件实现（C 类接口模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：对接口做基础自检（回环/扫描/读写/连接检测），具体协议请精修。
 */
#include "zc_adc_comp.h"
#include "zc_adc_api.h"
#include <string.h>

int zc_adc_selftest(const zc_adc_selftest_cfg_t *cfg, zc_adc_selftest_report_t *rep)
{
    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = ZC_ADC_STEP_CHECK;
    rep->step = ZC_ADC_STEP_RUN;
    zc_adc_cfg_t a = {0}; a.id = cfg->id; a.channel = cfg->ch; a.vref_mv = cfg->vref_mv;
    a.sampletime = ZC_ADC_SAMPLETIME_144;
    zc_adc_init(&a);
    uint32_t raw = 0;
    if (zc_adc_sample(cfg->id, cfg->ch, &raw) != 0) { rep->code = ZC_ADC_SELFTEST_FAIL_COMM; return 0; }
    rep->value = (int32_t)raw;
    rep->code = ZC_ADC_SELFTEST_PASS;

    rep->step = ZC_ADC_STEP_DONE;
    return 0;
}
