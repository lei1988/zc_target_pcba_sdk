/**
 * @file    board_config.h
 * @brief   隆丰电子 PCBA 外设引脚配置表（真值来源）
 *
 * 客户：隆丰电子
 * 主芯片：STM32F429ZIT6（Cortex-M4，180MHz，2MB Flash，256KB RAM）—— 待客户最终确认封装/容量
 * 操作系统：RT-Thread（沿用参考案例假定，待客户确认）
 *
 * 重要：本文件中的引脚号目前沿用仓库内既有参考案例
 * （user/board/stm32f429_customer_a/board_config.h）的分配作为占位值，
 * 尚未经过隆丰电子真实硬件资料核实。正式项目落地前必须替换为客户确认的
 * 真实引脚表，并重新走一遍引脚冲突核查（尤其是 LTDC 数据线与 USB/其他
 * 外设复用引脚冲突的检查，参考案例已修正过 2 处冲突，隆丰电子硬件不能假设
 * 与参考案例相同）。
 *
 * 修改本文件后需运行 tools/gen_board_config_table.py 重新生成 board_config.md。
 */
#ifndef __BOARD_CONFIG_H
#define __BOARD_CONFIG_H

/* ====================================================================
 * 1. 电机控制（FOC + SVPWM）—— 占位引脚，待客户确认
 * ==================================================================== */

#define BOARD_MOTOR_TIM             (1)          /* TIM1，互补输出 */
#define BOARD_MOTOR_PWM_FREQ_HZ     (20000)       /* 20kHz 载波频率 */

#define BOARD_MOTOR_CH_U            (1)           /* TIM1_CH1 */
#define BOARD_MOTOR_CH_V            (2)           /* TIM1_CH2 */
#define BOARD_MOTOR_CH_W            (3)           /* TIM1_CH3 */

#define BOARD_MOTOR_ADC_ID          (1)           /* ADC1 */
#define BOARD_MOTOR_ADC_VREF_MV     (3300)
#define BOARD_MOTOR_IA_CHANNEL      (10)          /* ADC1_IN10，占位 */
#define BOARD_MOTOR_IB_CHANNEL      (11)          /* ADC1_IN11，占位 */

/*
 * STM32F429 ADC 为 12-bit（soc_chip/arm/st/stm32f4xx/drv/drv_adc.c 里固定
 * 配置 ADC_RESOLUTION_12B），满量程计数值 4095；换到位宽不同的芯片时必须
 * 同步改这个值，zc_bl_motor_comp.c 内部只认这个字段，不再假设固定 12-bit。
 */
#define BOARD_MOTOR_ADC_MAX_COUNT   (4095)

#define BOARD_MOTOR_EN_PIN          ZC_PD10       /* 驱动器使能（高电平有效），占位 */
#define BOARD_MOTOR_FAULT_PIN       ZC_PD11       /* 故障输入（低电平触发），占位 */

/* 电流环 PI 参数，Q12 定点，测试用初始值，实机调参前不可直接用于产线 */
#define BOARD_MOTOR_PI_KP           (800)
#define BOARD_MOTOR_PI_KI           (40)
#define BOARD_MOTOR_IQ_REF          (300)

/*
 * 自检判定参数——均为测试用占位值，实机调参前不可直接用于产线判定。
 * 具体数值需要按电机规格（额定电流、堵转电流、绕组电阻等）与客户确认后
 * 重新标定，这里先给出结构占位，让自检流程能跑起来并给出可复现的结果。
 */
#define BOARD_MOTOR_SELFTEST_STARTUP_STEPS   (200)  /* 开环加速步数 */
#define BOARD_MOTOR_SELFTEST_SETTLE_SAMPLES  (50)   /* 稳态窗口采样次数 */
#define BOARD_MOTOR_SELFTEST_MIN_CURRENT_MA  (50)   /* 稳态平均电流下限（mA），低于判定"无电流响应" */
#define BOARD_MOTOR_SELFTEST_MAX_CURRENT_MA  (2000) /* 稳态平均电流上限（mA），高于判定"过流" */
#define BOARD_MOTOR_SELFTEST_STEP_DELAY_MS   (1)    /* 每次 step 之间的延时（毫秒） */

/* ====================================================================
 * 2. 光照度传感器（BH1750，I2C 接口）—— 占位引脚，待客户确认
 * ==================================================================== */

#define BOARD_LIGHT_I2C_ID          (1)           /* I2C1 */
#define BOARD_LIGHT_I2C_ADDR        (0x23)        /* BH1750 ADDR=GND */

#endif /* __BOARD_CONFIG_H */
