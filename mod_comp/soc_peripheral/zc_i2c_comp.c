/**
 * @file    zc_i2c_comp.c
 * @brief   I2C测试组件实现（C 类接口模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：对接口做基础自检（回环/扫描/读写/连接检测），具体协议请精修。
 */
#include "zc_i2c_comp.h"
#include "zc_i2c_api.h"
#include <string.h>

int zc_i2c_selftest(const zc_i2c_selftest_cfg_t *cfg, zc_i2c_selftest_report_t *rep)
{
    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = ZC_I2C_STEP_CHECK;
    rep->step = ZC_I2C_STEP_RUN;
    zc_i2c_cfg_t i = {0}; i.id = cfg->id; i.speed = ZC_I2C_SPEED_STANDARD;
    zc_i2c_init(&i);
    if (zc_i2c_probe(cfg->id, (uint8_t)cfg->dev_addr, cfg->timeout_ms ? cfg->timeout_ms : 50) != 0)
        { rep->code = ZC_I2C_SELFTEST_FAIL_COMM; return 0; }
    rep->value = 1;
    rep->code = ZC_I2C_SELFTEST_PASS;

    rep->step = ZC_I2C_STEP_DONE;
    return 0;
}
