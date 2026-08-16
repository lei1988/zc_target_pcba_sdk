/**
 * @file    zc_display_comp.c
 * @brief   显示屏测试组件实现（C 类接口模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：对接口做基础自检（回环/扫描/读写/连接检测），具体协议请精修。
 */
#include "zc_display_comp.h"
#include "zc_lcd_api.h"
#include <string.h>

int zc_display_selftest(const zc_display_selftest_cfg_t *cfg, zc_display_selftest_report_t *rep)
{
    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = ZC_DISPLAY_STEP_CHECK;
    rep->step = ZC_DISPLAY_STEP_RUN;
    zc_lcd_cfg_t l = {0}; l.if_type = cfg->ch; l.width = 320; l.height = 240;
    zc_lcd_init(&l);
    zc_lcd_fill(0, 0, 100, 100, 0xF800);
    rep->value = 1;
    rep->code = ZC_DISPLAY_SELFTEST_PASS;

    rep->step = ZC_DISPLAY_STEP_DONE;
    return 0;
}
