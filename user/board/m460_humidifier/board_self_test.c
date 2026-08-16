/**
 * @file    board_self_test.c
 * @brief   加湿器 PCBA 板级自检实现
 */
#include "board_self_test.h"
#include "board_config.h"
#include <string.h>

int board_run_self_test(board_selftest_report_t *report)
{
    if (!report) return -1;
    memset(report, 0, sizeof(*report));

#ifdef ZC_PWM_COMP_EN
    {
        zc_pwm_selftest_cfg_t cfg = {0};
        zc_pwm_selftest(&cfg, &report->pwm);
    }
#endif

#ifdef ZC_FAN_MOTOR_COMP_EN
    {
        zc_fan_motor_selftest_cfg_t cfg = {0};
        cfg.drive_ms = BOARD_FAN_MOTOR_DRIVE_MS;
        zc_fan_motor_self_test(&cfg, &report->fan_motor);
    }
#endif

#ifdef ZC_GPIO_COMP_EN
    {
        zc_gpio_selftest_cfg_t cfg = {0};
        zc_gpio_selftest(&cfg, &report->gpio);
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