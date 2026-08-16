/**
 * @file    zc_eeprom_comp.c
 * @brief   EEPROM测试组件实现（C 类接口模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：对接口做基础自检（回环/扫描/读写/连接检测），具体协议请精修。
 */
#include "zc_eeprom_comp.h"
#include "zc_i2c_api.h"
#include <string.h>

int zc_eeprom_selftest(const zc_eeprom_selftest_cfg_t *cfg, zc_eeprom_selftest_report_t *rep)
{
    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = ZC_EEPROM_STEP_CHECK;
    rep->step = ZC_EEPROM_STEP_RUN;
    zc_i2c_cfg_t i = {0}; i.id = cfg->id; i.speed = ZC_I2C_SPEED_STANDARD;
    zc_i2c_init(&i);
    uint8_t w = 0xA5, r = 0;
    zc_i2c_write_reg(cfg->id, (uint8_t)cfg->dev_addr, 0, &w, 1, 50);
    if (zc_i2c_read_reg(cfg->id, (uint8_t)cfg->dev_addr, 0, &r, 1, 50) != 0)
        { rep->code = ZC_EEPROM_SELFTEST_FAIL_COMM; return 0; }
    if (r != w) { rep->code = ZC_EEPROM_SELFTEST_FAIL_MISMATCH; return 0; }
    rep->value = 1;
    rep->code = ZC_EEPROM_SELFTEST_PASS;

    rep->step = ZC_EEPROM_STEP_DONE;
    return 0;
}
