#include <stdio.h>
#include "zc_config.h"

/*
 * 此前这里只检查了 BOARD_STM32F429_CUSTOMER_A，导致选中其他板子（如
 * BOARD_STM32F429_LONGFENG）时 board_init()/board_app_init() 不会被调用，
 * 板级代码编译了但从未真正运行——是一个真实存在的遗留 bug，这里统一改成
 * 只要选中了任意一款板子就进入板级流程。
 */
#if defined(BOARD_STM32F429_CUSTOMER_A) || defined(BOARD_STM32F429_LONGFENG)
#define ZC_BOARD_SELECTED
#include "board.h"
#endif

#if defined(BOARD_STM32F429_LONGFENG) && \
    (defined(ZC_BL_MOTOR_COMP_EN) || defined(ZC_LIGHT_COMP_EN))
#define ZC_BOARD_HAS_SELFTEST
#include "board_self_test.h"
#endif

void hello(void);

#ifdef ZC_BOARD_HAS_SELFTEST
/**
 * @brief 把电机自检结果码转成可读字符串，仅用于自测可执行文件打印
 */
static const char *motor_selftest_code_str(zc_bl_motor_selftest_code_t code)
{
    switch (code) {
    case ZC_BL_MOTOR_SELFTEST_PASS:             return "PASS";
    case ZC_BL_MOTOR_SELFTEST_FAIL_NOT_INIT:    return "FAIL_NOT_INIT";
    case ZC_BL_MOTOR_SELFTEST_FAIL_FAULT_PIN:   return "FAIL_FAULT_PIN";
    case ZC_BL_MOTOR_SELFTEST_FAIL_TRIPPED:     return "FAIL_TRIPPED";
    case ZC_BL_MOTOR_SELFTEST_FAIL_NO_CURRENT:  return "FAIL_NO_CURRENT";
    case ZC_BL_MOTOR_SELFTEST_FAIL_OVERCURRENT: return "FAIL_OVERCURRENT";
    default:                                    return "UNKNOWN";
    }
}

/**
 * @brief 打印板级自检报告（仅自测可执行文件使用，静态库不含 printf 依赖的这部分逻辑）
 */
static void print_self_test_report(const board_selftest_report_t *report)
{
    printf("==== board self test report ====\r\n");
    printf("motor: code=%s avg_current_ma=%ld executed_steps=%lu\r\n",
           motor_selftest_code_str(report->motor.code),
           (long)report->motor.avg_current_ma,
           (unsigned long)report->motor.executed_steps);
    if (report->light_ok) {
        printf("light: lux=%lu\r\n", (unsigned long)report->light_lux);
    } else {
        printf("light: read failed\r\n");
    }
    printf("=================================\r\n");
}
#endif

int main(void)
{
#ifdef ZC_BOARD_SELECTED
    board_init();       /* 时钟 + 全部 GPIO 初始化 */
    board_app_init();   /* 组装并启动各 mod_comp 组件（电机/传感器等）*/
#ifdef ZC_BOARD_HAS_SELFTEST
    {
        board_selftest_report_t report;
        board_run_self_test(&report);
        print_self_test_report(&report);
    }
#endif
#else
    hello();
    printf("hello ...\r\n");
#endif
    return 0;
}