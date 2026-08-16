/**
 * @file    board_self_test.c
 * @brief   隆丰电子 PCBA 板级自检实现
 */
#include "board_self_test.h"
#include "board_config.h"

#ifdef ZC_LIGHT_COMP_EN
#include "zc_light_comp.h"
#endif

#ifdef BSP_USING_TIMER
#include "zc_timer_api.h"
#endif

/**
 * @brief zc_bl_motor_selftest_cfg_t.step_delay 回调：每步之间延时若干毫秒
 *
 * 依赖 BSP_USING_TIMER（zc_delay_ms 由 drv/drv_timer.c 实现）。如果项目没有
 * 启用 TIMER 驱动，本回调不可用，board_run_self_test() 会改用 NULL（不延时，
 * 开环步进会尽可能快地空转，仅用于验证电流响应，不代表真实转速）。
 */
#ifdef BSP_USING_TIMER
static void self_test_step_delay(void)
{
    zc_delay_ms(BOARD_MOTOR_SELFTEST_STEP_DELAY_MS);
}
#endif

int board_run_self_test(board_selftest_report_t *report)
{
    if (!report) return -1;

    report->light_ok  = 0;
    report->light_lux = 0;

#ifdef ZC_BL_MOTOR_COMP_EN
    {
        zc_bl_motor_selftest_cfg_t motor_selftest_cfg = {0};

        motor_selftest_cfg.startup_step_count  = BOARD_MOTOR_SELFTEST_STARTUP_STEPS;
        motor_selftest_cfg.settle_sample_count = BOARD_MOTOR_SELFTEST_SETTLE_SAMPLES;
        motor_selftest_cfg.min_current_ma      = BOARD_MOTOR_SELFTEST_MIN_CURRENT_MA;
        motor_selftest_cfg.max_current_ma      = BOARD_MOTOR_SELFTEST_MAX_CURRENT_MA;
#ifdef BSP_USING_TIMER
        motor_selftest_cfg.step_delay = self_test_step_delay;
#else
        motor_selftest_cfg.step_delay = NULL;
#endif

        zc_bl_motor_self_test(&motor_selftest_cfg, &report->motor);
    }
#endif

#ifdef ZC_LIGHT_COMP_EN
    {
        uint32_t lux = 0;
        if (zc_light_read_lux(&lux) == 0) {
            report->light_ok  = 1;
            report->light_lux = lux;
        }
    }
#endif

    return 0;
}
