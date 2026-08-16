/**
 * @file    zc_nor_flash_comp.c
 * @brief   NOR Flash测试组件实现（C 类接口模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：对接口做基础自检（回环/扫描/读写/连接检测），具体协议请精修。
 */
#include "zc_nor_flash_comp.h"
#include "zc_spi_api.h"
#include <string.h>

int zc_nor_flash_selftest(const zc_nor_flash_selftest_cfg_t *cfg, zc_nor_flash_selftest_report_t *rep)
{
    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = ZC_NOR_FLASH_STEP_CHECK;
    rep->step = ZC_NOR_FLASH_STEP_RUN;
    zc_spi_cfg_t s = {0}; s.id = cfg->id; s.max_hz = 1000000; s.mode = ZC_SPI_MODE_0;
    zc_spi_init(&s);
    uint8_t tx[2] = {0x9F, 0x00}, rx[2] = {0};
    zc_spi_transfer(cfg->id, tx, rx, 2, 50);
    if (rx[0] == 0xFF || rx[0] == 0x00) { rep->code = ZC_NOR_FLASH_SELFTEST_FAIL_COMM; return 0; }
    rep->value = (int32_t)rx[0];
    rep->code = ZC_NOR_FLASH_SELFTEST_PASS;

    rep->step = ZC_NOR_FLASH_STEP_DONE;
    return 0;
}
