/**
 * @file    zc_usbpd_comp.c
 * @brief   USB-PD快充测试组件实现（C 类接口模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：对接口做基础自检（回环/扫描/读写/连接检测），具体协议请精修。
 */
#include "zc_usbpd_comp.h"
#include "zc_usb_api.h"
#include <string.h>

int zc_usbpd_selftest(const zc_usbpd_selftest_cfg_t *cfg, zc_usbpd_selftest_report_t *rep)
{
    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = ZC_USBPD_STEP_CHECK;
    rep->step = ZC_USBPD_STEP_RUN;
    zc_usb_cfg_t u = {0}; u.id = cfg->id; u.mode = ZC_USB_MODE_CDC_VCP;
    zc_usb_init(&u);
    if (!zc_usb_is_connected(cfg->id)) { rep->code = ZC_USBPD_SELFTEST_FAIL_COMM; return 0; }
    rep->value = 1;
    rep->code = ZC_USBPD_SELFTEST_PASS;

    rep->step = ZC_USBPD_STEP_DONE;
    return 0;
}
