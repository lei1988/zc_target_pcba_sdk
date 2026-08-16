/**
 * @file    board_self_test.c
 * @brief   智能手表 PCBA 板级自检实现
 */
#include "board_self_test.h"
#include "board_config.h"
#include <string.h>

int board_run_self_test(board_selftest_report_t *report)
{
    if (!report) return -1;
    memset(report, 0, sizeof(*report));

#ifdef ZC_DISPLAY_COMP_EN
    {
        zc_display_selftest_cfg_t cfg = {0};
        zc_display_selftest(&cfg, &report->display);
    }
#endif

#ifdef ZC_PPG_COMP_EN
    {
        zc_ppg_selftest_cfg_t cfg = {0};
        cfg.sample_count = BOARD_PPG_SAMPLE_COUNT;
        cfg.min_value = BOARD_PPG_MIN_VALUE;
        cfg.max_value = BOARD_PPG_MAX_VALUE;
        zc_ppg_self_test(&cfg, &report->ppg);
    }
#endif

#ifdef ZC_IMU_COMP_EN
    {
        zc_imu_selftest_cfg_t cfg = {0};
        cfg.sample_count = BOARD_IMU_SAMPLE_COUNT;
        cfg.min_value = BOARD_IMU_MIN_VALUE;
        cfg.max_value = BOARD_IMU_MAX_VALUE;
        zc_imu_self_test(&cfg, &report->imu);
    }
#endif

#ifdef ZC_BATTERY_COMP_EN
    {
        zc_battery_selftest_cfg_t cfg = {0};
        cfg.sample_count = BOARD_BATTERY_SAMPLE_COUNT;
        cfg.min_value = BOARD_BATTERY_MIN_VALUE;
        cfg.max_value = BOARD_BATTERY_MAX_VALUE;
        zc_battery_self_test(&cfg, &report->battery);
    }
#endif

#ifdef ZC_HAPTIC_COMP_EN
    {
        zc_haptic_selftest_cfg_t cfg = {0};
        cfg.drive_ms = BOARD_HAPTIC_DRIVE_MS;
        zc_haptic_self_test(&cfg, &report->haptic);
    }
#endif

#ifdef ZC_BUTTON_COMP_EN
    {
        zc_button_selftest_cfg_t cfg = {0};
        cfg.sample_count = BOARD_BUTTON_SAMPLE_COUNT;
        cfg.min_value = BOARD_BUTTON_MIN_VALUE;
        cfg.max_value = BOARD_BUTTON_MAX_VALUE;
        zc_button_self_test(&cfg, &report->button);
    }
#endif

    return 0;
}