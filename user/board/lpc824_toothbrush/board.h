/**
 * @file    board.h
 * @brief   电动牙刷 LPC824 PCBA 板级初始化接口
 */
#ifndef __BOARD_H
#define __BOARD_H

#include "board_config.h"
#include "fsl_gpio.h"
#include "zc_pin_def.h"

#if !defined(LPC824)
#error "BOARD_LPC824_TOOTHBRUSH requires SOC chip LPC824 (NXP)"
#endif

void board_init(void);
void board_app_init(void);

#endif /* __BOARD_H */
