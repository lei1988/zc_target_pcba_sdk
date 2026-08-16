/**
 * @file    board_self_test.c
 * @brief   空气炸锅 PCBA 板级自检实现
 */
#include "board_self_test.h"
#include "board_config.h"
#include <string.h>

#ifdef BSP_USING_TIMER
#include "zc_timer_api.h"
static void self_test_delay_ms(uint32_t ms) { zc_delay_ms(ms); }
#endif

int board_run_self_test(board_selftest_report_t *report)
{
    if (!report) return -1;

    memset(report, 0, sizeof(*report));

#ifdef ZC_HEATER_COMP_EN
    {
        zc_heater_selftest_cfg_t cfg = {0};
        cfg.drive_ms = BOARD_HEATER_DRIVE_MS;
        zc_heater_self_test(&cfg, &report->heater);
    }
#endif

#ifdef ZC_FAN_MOTOR_COMP_EN
    {
        zc_fan_motor_selftest_cfg_t cfg = {0};
        cfg.drive_ms = BOARD_FAN_DRIVE_MS;
        zc_fan_motor_self_test(&cfg, &report->fan);
    }
#endif

#ifdef ZC_TEMP_COMP_EN
    {
        zc_temp_selftest_cfg_t cfg = {0};
        cfg.sample_count = BOARD_TEMP_SAMPLE_COUNT;
        cfg.min_value    = BOARD_TEMP_MIN_MV;
        cfg.max_value    = BOARD_TEMP_MAX_MV;
        zc_temp_self_test(&cfg, &report->temp);
    }
#endif

#ifdef ZC_BUZZER_COMP_EN
    {
        zc_buzzer_selftest_cfg_t cfg = {0};
        cfg.drive_ms = BOARD_BUZZER_DRIVE_MS;
        zc_buzzer_self_test(&cfg, &report->buzzer);
    }
#endif

#ifdef ZC_BUTTON_COMP_EN
    {
        zc_button_selftest_cfg_t cfg = {0};
        cfg.sample_count = BOARD_BUTTON_SAMPLE_COUNT;
        cfg.min_value    = BOARD_BUTTON_MIN_VALUE;
        cfg.max_value    = BOARD_BUTTON_MAX_VALUE;
        zc_button_self_test(&cfg, &report->button);
    }
#endif

    return 0;
}
