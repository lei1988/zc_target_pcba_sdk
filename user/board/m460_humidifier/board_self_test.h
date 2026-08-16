/**
 * @file    board_self_test.h
 * @brief   加湿器 PCBA 板级自检入口
 */
#ifndef __BOARD_SELF_TEST_H
#define __BOARD_SELF_TEST_H

#include <stdint.h>
#include "zc_pwm_comp.h"
#include "zc_fan_motor_comp.h"
#include "zc_gpio_comp.h"
#include "zc_temp_comp.h"
#include "zc_led_comp.h"
#include "zc_button_comp.h"

typedef struct {
    zc_pwm_selftest_report_t pwm;
    zc_fan_motor_selftest_report_t fan_motor;
    zc_gpio_selftest_report_t gpio;
    zc_temp_selftest_report_t temp;
    zc_led_selftest_report_t led;
    zc_button_selftest_report_t button;
} board_selftest_report_t;

int board_run_self_test(board_selftest_report_t *report);

#endif /* __BOARD_SELF_TEST_H */