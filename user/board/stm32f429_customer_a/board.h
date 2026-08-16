#ifndef __BOARD_H
#define __BOARD_H

#include "board_config.h"
#include "stm32f4xx_hal.h"
#include "zc_pin_def.h"

#if !defined(STM32F429xx)
#error "BOARD_STM32F429_CUSTOMER_A requires SOC chip STM32F429x " \
       "(Soc Chip Select -> ARM Architecture -> ST -> STM32F4xx -> STM32F429x)"
#endif

/* 系统时钟：STM32F429 @180MHz，使用外部 8MHz 晶振 */
#define BOARD_HSE_HZ       8000000U
#define BOARD_SYSCLK_HZ  180000000U

void board_init(void);           /* 板级初始化（时钟 + 所有 GPIO）*/
void board_motor_gpio_init(void);
void board_flash_gpio_init(void);
void board_led_gpio_init(void);
void board_usb_gpio_init(void);
void board_light_gpio_init(void);

#endif /* __BOARD_H */
