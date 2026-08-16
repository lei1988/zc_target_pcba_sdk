/**
 * @file    zc_can_comp.c
 * @brief   CAN测试组件实现（C 类接口模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：对接口做基础自检（回环/扫描/读写/连接检测），具体协议请精修。
 */
#include "zc_can_comp.h"
#include "zc_can_api.h"
#include <string.h>

int zc_can_selftest(const zc_can_selftest_cfg_t *cfg, zc_can_selftest_report_t *rep)
{
    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = ZC_CAN_STEP_CHECK;
    rep->step = ZC_CAN_STEP_RUN;
    zc_can_cfg_t cc = {0}; cc.id = cfg->id; cc.baudrate = cfg->freq_hz ? cfg->freq_hz : 500000;
    cc.mode = ZC_CAN_MODE_LOOPBACK;
    zc_can_init(&cc);
    zc_can_filter_accept_all(cfg->id);
    zc_can_frame_t f = {0}, r = {0};
    f.id = 0x123; f.dlc = 1; f.data[0] = 0xA5;
    zc_can_send(cfg->id, &f, 100);
    if (zc_can_recv(cfg->id, &r, 100) != 0 || r.data[0] != 0xA5)
        { rep->code = ZC_CAN_SELFTEST_FAIL_MISMATCH; return 0; }
    rep->value = 1;
    rep->code = ZC_CAN_SELFTEST_PASS;

    rep->step = ZC_CAN_STEP_DONE;
    return 0;
}
