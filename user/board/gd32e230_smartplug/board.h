/**
 * @file    board.h
 * @brief   智能插座 GD32E230 PCBA 板级初始化接口
 */
#ifndef __BOARD_H
#define __BOARD_H

#include "board_config.h"
#include "gd32e23x.h"
#include "zc_pin_def.h"

#if !defined(GD32E230)
#error "BOARD_GD32E230_SMARTPLUG requires SOC chip GD32E230 (GigaDevice)"
#endif

void board_init(void);
void board_app_init(void);

#endif /* __BOARD_H */
