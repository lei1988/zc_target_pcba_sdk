/**
 * @file    zc_sd_card_comp.c
 * @brief   SD卡测试组件实现（C 类接口模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：对接口做基础自检（回环/扫描/读写/连接检测），具体协议请精修。
 */
#include "zc_sd_card_comp.h"
#include "zc_sdio_api.h"
#include <string.h>

int zc_sd_card_selftest(const zc_sd_card_selftest_cfg_t *cfg, zc_sd_card_selftest_report_t *rep)
{
    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = ZC_SD_CARD_STEP_CHECK;
    rep->step = ZC_SD_CARD_STEP_RUN;
    zc_sdio_cfg_t s = {0}; s.id = cfg->id; s.bus_width = ZC_SDIO_BUS_WIDTH_1B; s.clk_hz = 400000;
    zc_sdio_init(&s);
    zc_sdio_card_info_t info;
    if (zc_sdio_get_card_info(cfg->id, &info) != 0) { rep->code = ZC_SD_CARD_SELFTEST_FAIL_COMM; return 0; }
    rep->value = (int32_t)info.capacity_mb;
    rep->code = ZC_SD_CARD_SELFTEST_PASS;

    rep->step = ZC_SD_CARD_STEP_DONE;
    return 0;
}
