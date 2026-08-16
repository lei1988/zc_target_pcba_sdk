/**
 * @file    board_self_test.c
 * @brief   烟雾探测器 PCBA 板级自检实现
 */
#include "board_self_test.h"
#include "board_config.h"
#include <string.h>

int board_run_self_test(board_selftest_report_t *report)
{
    if (!report) return -1;
    memset(report, 0, sizeof(*report));

#ifdef ZC_ADC_COMP_EN
    {
        zc_adc_selftest_cfg_t cfg = {0};
        zc_adc_selftest(&cfg, &report->adc);
    }
#endif

#ifdef ZC_BUZZER_COMP_EN
    {
        zc_buzzer_selftest_cfg_t cfg = {0};
        cfg.drive_ms = BOARD_BUZZER_DRIVE_MS;
        zc_buzzer_self_test(&cfg, &report->buzzer);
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

#ifdef ZC_LED_COMP_EN
    {
        zc_led_selftest_cfg_t cfg = {0};
        cfg.drive_ms = BOARD_LED_DRIVE_MS;
        zc_led_self_test(&cfg, &report->led);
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