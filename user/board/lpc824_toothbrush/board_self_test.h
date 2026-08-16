/**
 * @file    board_self_test.h
 * @brief   电动牙刷 PCBA 板级自检入口
 */
#ifndef __BOARD_SELF_TEST_H
#define __BOARD_SELF_TEST_H

#include <stdint.h>
#include "zc_bh_motor_comp.h"
#include "zc_battery_comp.h"
#include "zc_button_comp.h"
#include "zc_led_comp.h"

typedef struct {
    zc_bh_motor_selftest_report_t bh_motor;
    zc_battery_selftest_report_t battery;
    zc_button_selftest_report_t button;
    zc_led_selftest_report_t led;
} board_selftest_report_t;

int board_run_self_test(board_selftest_report_t *report);

#endif /* __BOARD_SELF_TEST_H */