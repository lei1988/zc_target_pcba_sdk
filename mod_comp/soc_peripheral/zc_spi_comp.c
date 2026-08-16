/**
 * @file    zc_spi_comp.c
 * @brief   SPI测试组件实现（C 类接口模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：对接口做基础自检（回环/扫描/读写/连接检测），具体协议请精修。
 */
#include "zc_spi_comp.h"
#include "zc_spi_api.h"
#include <string.h>

int zc_spi_selftest(const zc_spi_selftest_cfg_t *cfg, zc_spi_selftest_report_t *rep)
{
    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = ZC_SPI_STEP_CHECK;
    rep->step = ZC_SPI_STEP_RUN;
    zc_spi_cfg_t s = {0}; s.id = cfg->id; s.max_hz = cfg->freq_hz ? cfg->freq_hz : 1000000;
    s.mode = ZC_SPI_MODE_0;
    zc_spi_init(&s);
    uint8_t tx[2] = {0xA5, 0x5A}, rx[2] = {0};
    zc_spi_transfer(cfg->id, tx, rx, 2, cfg->timeout_ms ? cfg->timeout_ms : 50);
    if (rx[0] != tx[0] || rx[1] != tx[1]) { rep->code = ZC_SPI_SELFTEST_FAIL_MISMATCH; return 0; }
    rep->value = 1;
    rep->code = ZC_SPI_SELFTEST_PASS;

    rep->step = ZC_SPI_STEP_DONE;
    return 0;
}
