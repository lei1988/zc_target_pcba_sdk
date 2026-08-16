/**
 * @file    board.c
 * @brief   扫地机器人 ESP32-S3 PCBA 板级初始化实现（BSP 适配）
 *
 * 芯片相关 BSP：系统时钟树 + GPIO 时钟使能。各家 HAL 时钟 API 不同，
 * 此处给出骨架，按对应芯片 HAL 手册补时钟配置。
 */
#include "board.h"

void board_init(void)
{
    /* TODO: 按 ESP32-S3 HAL 手册补系统时钟配置 */
}
