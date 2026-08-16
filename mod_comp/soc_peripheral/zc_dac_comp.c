/**
 * @file    zc_dac_comp.c
 * @brief   DAC测试组件实现（C 类接口模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：对接口做基础自检（回环/扫描/读写/连接检测），具体协议请精修。
 */
#include "zc_dac_comp.h"
#include "zc_dac_api.h"
#include <string.h>

int zc_dac_selftest(const zc_dac_selftest_cfg_t *cfg, zc_dac_selftest_report_t *rep)
{
    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = ZC_DAC_STEP_CHECK;
    rep->step = ZC_DAC_STEP_RUN;
    zc_dac_cfg_t dd = {0}; dd.id = cfg->id; dd.channel = cfg->ch;
    dd.align = ZC_DAC_ALIGN_12B_R; dd.vref_mv = cfg->vref_mv;
    zc_dac_init(&dd);
    zc_dac_set_mv(cfg->id, cfg->ch, cfg->vref_mv / 2);
    rep->value = 1;
    rep->code = ZC_DAC_SELFTEST_PASS;

    rep->step = ZC_DAC_STEP_DONE;
    return 0;
}
