/**
 * @file    board.h
 * @brief   隆丰电子 STM32F429 PCBA 板级初始化接口
 */
#ifndef __BOARD_H
#define __BOARD_H

#include "board_config.h"
#include "stm32f4xx_hal.h"
#include "zc_pin_def.h"

#if !defined(STM32F429xx)
#error "BOARD_STM32F429_LONGFENG requires SOC chip STM32F429x " \
       "(Soc Chip Select -> ARM Architecture -> ST -> STM32F4xx -> STM32F429x)"
#endif

/** @brief 系统时钟：STM32F429 @180MHz，使用外部 8MHz 晶振（沿用参考案例假定，待客户确认）*/
#define BOARD_HSE_HZ       8000000U
#define BOARD_SYSCLK_HZ  180000000U

/** @brief 板级初始化（时钟 + 全部 GPIO），由 main() 在启动早期调用一次 */
void board_init(void);

/** @brief 组装并注册各 mod_comp 测试组件（电机 FOC / 光照传感器），由 main() 在 board_init() 之后调用 */
void board_app_init(void);

#endif /* __BOARD_H */
