/**
 * @file    zc_rs485_comp.c
 * @brief   RS485测试组件实现（C 类接口模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：对接口做基础自检（回环/扫描/读写/连接检测），具体协议请精修。
 */
#include "zc_rs485_comp.h"
#include "zc_uart_api.h"
#include <string.h>

int zc_rs485_selftest(const zc_rs485_selftest_cfg_t *cfg, zc_rs485_selftest_report_t *rep)
{
    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = ZC_RS485_STEP_CHECK;
    rep->step = ZC_RS485_STEP_RUN;
    zc_uart_cfg_t u = {0}; u.id = cfg->id; u.baudrate = cfg->freq_hz ? cfg->freq_hz : 115200;
    zc_uart_init(&u);
    uint8_t tx[4] = {0xAA, 0x55, 0x00, 0xFF}, rx[4] = {0};
    zc_uart_send(cfg->id, tx, 4, 100);
    if (zc_uart_recv(cfg->id, rx, 4, cfg->timeout_ms ? cfg->timeout_ms : 100) != 0)
        { rep->code = ZC_RS485_SELFTEST_FAIL_COMM; return 0; }
    if (memcmp(tx, rx, 4) != 0) { rep->code = ZC_RS485_SELFTEST_FAIL_MISMATCH; return 0; }
    rep->value = 1;
    rep->code = ZC_RS485_SELFTEST_PASS;

    rep->step = ZC_RS485_STEP_DONE;
    return 0;
}
