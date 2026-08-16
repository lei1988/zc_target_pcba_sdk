/**
 * @file    board_self_test.h
 * @brief   烟雾探测器 PCBA 板级自检入口
 */
#ifndef __BOARD_SELF_TEST_H
#define __BOARD_SELF_TEST_H

#include <stdint.h>
#include "zc_adc_comp.h"
#include "zc_buzzer_comp.h"
#include "zc_battery_comp.h"
#include "zc_led_comp.h"
#include "zc_button_comp.h"

typedef struct {
    zc_adc_selftest_report_t adc;
    zc_buzzer_selftest_report_t buzzer;
    zc_battery_selftest_report_t battery;
    zc_led_selftest_report_t led;
    zc_button_selftest_report_t button;
} board_selftest_report_t;

int board_run_self_test(board_selftest_report_t *report);

#endif /* __BOARD_SELF_TEST_H */