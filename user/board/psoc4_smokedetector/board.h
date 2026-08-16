/**
 * @file    board.h
 * @brief   烟雾探测器 PSoC4 PCBA 板级初始化接口
 */
#ifndef __BOARD_H
#define __BOARD_H

#include "board_config.h"
#include "cy_device.h"
#include "zc_pin_def.h"

#if !defined(CY_PSOC4100)
#error "BOARD_PSOC4_SMOKEDETECTOR requires SOC chip PSoC4 (Infineon)"
#endif

void board_init(void);
void board_app_init(void);

#endif /* __BOARD_H */
