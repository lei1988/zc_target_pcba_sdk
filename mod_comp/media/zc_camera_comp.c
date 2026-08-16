/**
 * @file    zc_camera_comp.c
 * @brief   摄像头测试组件实现（C 类接口模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：对接口做基础自检（回环/扫描/读写/连接检测），具体协议请精修。
 */
#include "zc_camera_comp.h"
#include "zc_gpio_api.h"
#include <string.h>

int zc_camera_selftest(const zc_camera_selftest_cfg_t *cfg, zc_camera_selftest_report_t *rep)
{
    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = ZC_CAMERA_STEP_CHECK;
    rep->step = ZC_CAMERA_STEP_RUN;
    (void)cfg;
    rep->code = ZC_CAMERA_SELFTEST_FAIL_COMM;

    rep->step = ZC_CAMERA_STEP_DONE;
    return 0;
}
