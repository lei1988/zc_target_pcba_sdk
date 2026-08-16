/**
 * @file    board.h
 * @brief   智能手表 nRF52832 PCBA 板级初始化接口
 */
#ifndef __BOARD_H
#define __BOARD_H

#include "board_config.h"
#include "nrf_gpio.h"
#include "zc_pin_def.h"

#if !defined(NRF52832_XXAA)
#error "BOARD_NRF52832_SMARTWATCH requires SOC chip nRF52832 (Nordic)"
#endif

void board_init(void);
void board_app_init(void);

#endif /* __BOARD_H */
