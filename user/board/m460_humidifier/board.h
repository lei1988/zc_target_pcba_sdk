/**
 * @file    board.h
 * @brief   加湿器 M460ACAE PCBA 板级初始化接口
 */
#ifndef __BOARD_H
#define __BOARD_H

#include "board_config.h"
#include "m460.h"
#include "zc_pin_def.h"

#if !defined(M460ACAE)
#error "BOARD_M460_HUMIDIFIER requires SOC chip M460ACAE (Nuvoton)"
#endif

void board_init(void);
void board_app_init(void);

#endif /* __BOARD_H */
