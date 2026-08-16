/**
 * @file    board.h
 * @brief   扫地机器人 ESP32-S3 PCBA 板级初始化接口
 */
#ifndef __BOARD_H
#define __BOARD_H

#include "board_config.h"
#include "zc_pin_def.h"

#if !defined(SOC_ESP32S3)
#error "BOARD_ESP32S3_ROBOTVACUUM requires SOC chip ESP32-S3 (Espressif)"
#endif

void board_init(void);
void board_app_init(void);

#endif /* __BOARD_H */
