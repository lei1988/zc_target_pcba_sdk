/**
 * @file    zc_gpio_comp.c
 * @brief   GPIO测试组件实现（C 类接口模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：对接口做基础自检（回环/扫描/读写/连接检测），具体协议请精修。
 */
#include "zc_gpio_comp.h"
#include "zc_gpio_api.h"
#include <string.h>

int zc_gpio_selftest(const zc_gpio_selftest_cfg_t *cfg, zc_gpio_selftest_report_t *rep)
{
    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = ZC_GPIO_STEP_CHECK;
    rep->step = ZC_GPIO_STEP_RUN;
    zc_gpio_init(cfg->pin, ZC_GPIO_MODE_OUT_PP, ZC_GPIO_PULL_NONE, ZC_GPIO_SPEED_HIGH);
    zc_gpio_write(cfg->pin, 0);
    if (zc_gpio_read(cfg->pin) != 0) { rep->code = ZC_GPIO_SELFTEST_FAIL_MISMATCH; return 0; }
    zc_gpio_write(cfg->pin, 1);
    if (zc_gpio_read(cfg->pin) != 1) { rep->code = ZC_GPIO_SELFTEST_FAIL_MISMATCH; return 0; }
    rep->code = ZC_GPIO_SELFTEST_PASS;

    rep->step = ZC_GPIO_STEP_DONE;
    return 0;
}
