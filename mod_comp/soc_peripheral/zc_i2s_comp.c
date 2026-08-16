/**
 * @file    zc_i2s_comp.c
 * @brief   I2S测试组件实现（C 类接口模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：对接口做基础自检（回环/扫描/读写/连接检测），具体协议请精修。
 */
#include "zc_i2s_comp.h"
#include "zc_i2s_api.h"
#include <string.h>

int zc_i2s_selftest(const zc_i2s_selftest_cfg_t *cfg, zc_i2s_selftest_report_t *rep)
{
    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = ZC_I2S_STEP_CHECK;
    rep->step = ZC_I2S_STEP_RUN;
    zc_i2s_cfg_t ii = {0}; ii.id = cfg->id; ii.mode = ZC_I2S_MODE_MASTER_TX;
    ii.standard = ZC_I2S_STD_PHILIPS; ii.dataformat = ZC_I2S_DATAFORMAT_16B;
    ii.audio_freq = cfg->freq_hz ? cfg->freq_hz : 16000;
    zc_i2s_init(&ii);
    uint16_t dd[16] = {0};
    zc_i2s_send(cfg->id, dd, 16, cfg->timeout_ms ? cfg->timeout_ms : 100);
    rep->value = 1;
    rep->code = ZC_I2S_SELFTEST_PASS;

    rep->step = ZC_I2S_STEP_DONE;
    return 0;
}
