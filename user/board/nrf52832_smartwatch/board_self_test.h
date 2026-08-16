/**
 * @file    board_self_test.h
 * @brief   智能手表 PCBA 板级自检入口
 */
#ifndef __BOARD_SELF_TEST_H
#define __BOARD_SELF_TEST_H

#include <stdint.h>
#include "zc_display_comp.h"
#include "zc_ppg_comp.h"
#include "zc_imu_comp.h"
#include "zc_battery_comp.h"
#include "zc_haptic_comp.h"
#include "zc_button_comp.h"

typedef struct {
    zc_display_selftest_report_t display;
    zc_ppg_selftest_report_t ppg;
    zc_imu_selftest_report_t imu;
    zc_battery_selftest_report_t battery;
    zc_haptic_selftest_report_t haptic;
    zc_button_selftest_report_t button;
} board_selftest_report_t;

int board_run_self_test(board_selftest_report_t *report);

#endif /* __BOARD_SELF_TEST_H */