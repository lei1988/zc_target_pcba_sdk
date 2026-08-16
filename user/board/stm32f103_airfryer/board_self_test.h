/**
 * @file    board_self_test.h
 * @brief   空气炸锅 PCBA 板级自检入口
 *
 * 汇总加热/风扇/温度/蜂鸣器/按键自检，产出一份可打印的自检报告。
 * 本函数不在 board_app_init() 里自动调用——何时触发测试由客户程序决定。
 */
#ifndef __BOARD_SELF_TEST_H
#define __BOARD_SELF_TEST_H

#include <stdint.h>
#include "zc_heater_comp.h"
#include "zc_fan_motor_comp.h"
#include "zc_temp_comp.h"
#include "zc_buzzer_comp.h"
#include "zc_button_comp.h"

/** @brief 板级自检汇总结果 */
typedef struct {
    zc_heater_selftest_report_t    heater;     /**< 加热丝自检报告 */
    zc_fan_motor_selftest_report_t fan;        /**< 风扇自检报告 */
    zc_temp_selftest_report_t      temp;       /**< 温度传感器自检报告 */
    zc_buzzer_selftest_report_t    buzzer;     /**< 蜂鸣器自检报告 */
    zc_button_selftest_report_t    button;     /**< 按键自检报告 */
} board_selftest_report_t;

/**
 * @brief 执行一次完整板级自检（阻塞式）
 * @param[out] report 输出汇总报告
 * @return 0 成功执行（report 里看各项 code），-1 参数无效
 */
int board_run_self_test(board_selftest_report_t *report);

#endif /* __BOARD_SELF_TEST_H */
