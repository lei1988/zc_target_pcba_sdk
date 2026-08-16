/**
 * @file    board_self_test.h
 * @brief   智能插座 PCBA 板级自检入口
 */
#ifndef __BOARD_SELF_TEST_H
#define __BOARD_SELF_TEST_H

#include <stdint.h>
#include "zc_gpio_comp.h"
#include "zc_meter_comp.h"
#include "zc_temp_comp.h"
#include "zc_button_comp.h"

typedef struct {
    zc_gpio_selftest_report_t gpio;
    zc_meter_selftest_report_t meter;
    zc_temp_selftest_report_t temp;
    zc_button_selftest_report_t button;
} board_selftest_report_t;

int board_run_self_test(board_selftest_report_t *report);

#endif /* __BOARD_SELF_TEST_H */