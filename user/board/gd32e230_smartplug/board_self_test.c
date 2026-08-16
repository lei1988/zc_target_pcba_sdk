/**
 * @file    board_self_test.c
 * @brief   智能插座 PCBA 板级自检实现
 */
#include "board_self_test.h"
#include "board_config.h"
#include <string.h>

int board_run_self_test(board_selftest_report_t *report)
{
    if (!report) return -1;
    memset(report, 0, sizeof(*report));

#ifdef ZC_GPIO_COMP_EN
    {
        zc_gpio_selftest_cfg_t cfg = {0};
        zc_gpio_selftest(&cfg, &report->gpio);
    }
#endif

#ifdef ZC_METER_COMP_EN
    {
        zc_meter_selftest_cfg_t cfg = {0};
        cfg.sample_count = BOARD_METER_SAMPLE_COUNT;
        cfg.min_value = BOARD_METER_MIN_VALUE;
        cfg.max_value = BOARD_METER_MAX_VALUE;
        zc_meter_self_test(&cfg, &report->meter);
    }
#endif

#ifdef ZC_TEMP_COMP_EN
    {
        zc_temp_selftest_cfg_t cfg = {0};
        cfg.sample_count = BOARD_TEMP_SAMPLE_COUNT;
        cfg.min_value = BOARD_TEMP_MIN_VALUE;
        cfg.max_value = BOARD_TEMP_MAX_VALUE;
        zc_temp_self_test(&cfg, &report->temp);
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