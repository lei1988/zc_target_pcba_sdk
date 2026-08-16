/**
 * @file    board_self_test.c
 * @brief   扫地机器人 PCBA 板级自检实现
 */
#include "board_self_test.h"
#include "board_config.h"
#include <string.h>

int board_run_self_test(board_selftest_report_t *report)
{
    if (!report) return -1;
    memset(report, 0, sizeof(*report));

#ifdef ZC_BH_MOTOR_COMP_EN
    {
        zc_bh_motor_selftest_cfg_t cfg = {0};
        cfg.drive_ms = BOARD_BH_MOTOR_DRIVE_MS;
        zc_bh_motor_self_test(&cfg, &report->bh_motor);
    }
#endif

#ifdef ZC_LIDAR_COMP_EN
    {
        zc_lidar_selftest_cfg_t cfg = {0};
        cfg.sample_count = BOARD_LIDAR_SAMPLE_COUNT;
        cfg.min_value = BOARD_LIDAR_MIN_VALUE;
        cfg.max_value = BOARD_LIDAR_MAX_VALUE;
        zc_lidar_self_test(&cfg, &report->lidar);
    }
#endif

#ifdef ZC_TOF_COMP_EN
    {
        zc_tof_selftest_cfg_t cfg = {0};
        cfg.sample_count = BOARD_TOF_SAMPLE_COUNT;
        cfg.min_value = BOARD_TOF_MIN_VALUE;
        cfg.max_value = BOARD_TOF_MAX_VALUE;
        zc_tof_self_test(&cfg, &report->tof);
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

#ifdef ZC_SPEAKER_COMP_EN
    {
        zc_speaker_selftest_cfg_t cfg = {0};
        cfg.drive_ms = BOARD_SPEAKER_DRIVE_MS;
        zc_speaker_self_test(&cfg, &report->speaker);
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

#ifdef ZC_LED_COMP_EN
    {
        zc_led_selftest_cfg_t cfg = {0};
        cfg.drive_ms = BOARD_LED_DRIVE_MS;
        zc_led_self_test(&cfg, &report->led);
    }
#endif

    return 0;
}