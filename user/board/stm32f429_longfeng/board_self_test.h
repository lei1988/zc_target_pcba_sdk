/**
 * @file    board_self_test.h
 * @brief   隆丰电子 PCBA 板级自检入口
 *
 * 汇总电机 FOC 自检 + 光照传感器读值合理性检查，产出一份可打印的自检报告。
 *
 * 本函数不在 board_app_init() 里自动调用——库交付给客户后，何时触发测试
 * 由客户自己的程序决定（对应产品定义说明里"SDK 不能代替客户决定何时执行
 * 测试"的原则）；自测可执行文件里由 main.c 主动调用并打印结果。
 */
#ifndef __BOARD_SELF_TEST_H
#define __BOARD_SELF_TEST_H

#include <stdint.h>
#include "zc_bl_motor_comp.h"

/**
 * @brief 板级自检汇总结果
 */
typedef struct {
    zc_bl_motor_selftest_report_t motor;       /**< 电机自检报告 */
    uint8_t                       light_ok;    /**< 1=光照传感器读数正常，0=读取失败 */
    uint32_t                      light_lux;   /**< 最近一次读到的光照值（lux），仅 light_ok=1 时有效 */
} board_selftest_report_t;

/**
 * @brief 执行一次完整板级自检（阻塞式，电机自检 + 光照传感器读值）
 *
 * 前提：board_init() 与 board_app_init() 已经执行过（即各外设已初始化）。
 *
 * @param[out] report 输出汇总报告
 * @return 0 成功执行（report 里看具体各项是否通过），-1 参数无效
 */
int board_run_self_test(board_selftest_report_t *report);

#endif /* __BOARD_SELF_TEST_H */
