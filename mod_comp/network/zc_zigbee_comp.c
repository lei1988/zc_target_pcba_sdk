/**
 * @file    zc_zigbee_comp.c
 * @brief   Zigbee/Thread测试组件实现（C 类接口模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：对接口做基础自检（回环/扫描/读写/连接检测），具体协议请精修。
 */
#include "zc_zigbee_comp.h"
#include "zc_uart_api.h"
#include <string.h>

int zc_zigbee_selftest(const zc_zigbee_selftest_cfg_t *cfg, zc_zigbee_selftest_report_t *rep)
{
    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = ZC_ZIGBEE_STEP_CHECK;
    rep->step = ZC_ZIGBEE_STEP_RUN;
    zc_uart_cfg_t u = {0}; u.id = cfg->id; u.baudrate = cfg->freq_hz ? cfg->freq_hz : 115200;
    zc_uart_init(&u);
    uint8_t probe[2] = {'A','T'};
    zc_uart_send(cfg->id, probe, 2, 100);
    uint8_t rsp[8] = {0};
    if (zc_uart_recv(cfg->id, rsp, 4, cfg->timeout_ms ? cfg->timeout_ms : 200) != 0)
        { rep->code = ZC_ZIGBEE_SELFTEST_FAIL_COMM; return 0; }
    rep->value = 1;
    rep->code = ZC_ZIGBEE_SELFTEST_PASS;

    rep->step = ZC_ZIGBEE_STEP_DONE;
    return 0;
}
