/**
 * @file    board.h
 * @brief   筋膜枪 TM4C123Gx PCBA 板级初始化接口
 */
#ifndef __BOARD_H
#define __BOARD_H

#include "board_config.h"
#include "hw_gpio.h"
#include "zc_pin_def.h"

#if !defined(TM4C123Gx)
#error "BOARD_TM4C123_MASSAGEGUN requires SOC chip TM4C123Gx (TI)"
#endif

void board_init(void);
void board_app_init(void);

#endif /* __BOARD_H */
