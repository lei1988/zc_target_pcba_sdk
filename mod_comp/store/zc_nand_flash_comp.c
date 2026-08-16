/**
 * @file    zc_nand_flash_comp.c
 * @brief   NAND Flash测试组件实现（C 类接口模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：对接口做基础自检（回环/扫描/读写/连接检测），具体协议请精修。
 */
#include "zc_nand_flash_comp.h"
#include "zc_gpio_api.h"
#include <string.h>

int zc_nand_flash_selftest(const zc_nand_flash_selftest_cfg_t *cfg, zc_nand_flash_selftest_report_t *rep)
{
    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = ZC_NAND_FLASH_STEP_CHECK;
    rep->step = ZC_NAND_FLASH_STEP_RUN;
    (void)cfg;
    /* 该外设缺少 soc_perip 契约接口，自检暂未实现，待补充契约后完善 */
    rep->code = ZC_NAND_FLASH_SELFTEST_FAIL_COMM;

    rep->step = ZC_NAND_FLASH_STEP_DONE;
    return 0;
}
