/**
 * @file    board.h
 * @brief   空气炸锅 STM32F103 PCBA 板级初始化接口
 */
#ifndef __BOARD_H
#define __BOARD_H

#include "board_config.h"
#include "stm32f1xx_hal.h"
#include "zc_pin_def.h"

#if !defined(STM32F103xB)
#error "BOARD_STM32F103_AIRFRYER requires SOC chip STM32F103C8 " \
       "(Soc Chip Select -> ARM Architecture -> ST -> STM32F1xx)"
#endif

/** @brief 系统时钟：STM32F103 @72MHz，外部 8MHz 晶振 */
#define BOARD_HSE_HZ       8000000U
#define BOARD_SYSCLK_HZ  72000000U

/** @brief 板级初始化（时钟 + 全部 GPIO），由 main() 启动早期调用一次 */
void board_init(void);

/** @brief 组装并注册各 mod_comp 测试组件，由 main() 在 board_init() 之后调用 */
void board_app_init(void);

#endif /* __BOARD_H */
