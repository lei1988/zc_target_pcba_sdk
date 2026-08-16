#ifndef __ZC_GPIO_API_H
#define __ZC_GPIO_API_H

#include <stdint.h>
#include "zc_pin_def.h"

typedef enum {
    ZC_GPIO_MODE_INPUT    = 0,
    ZC_GPIO_MODE_OUT_PP   = 1,   /* 推挽输出 */
    ZC_GPIO_MODE_OUT_OD   = 2,   /* 开漏输出 */
    ZC_GPIO_MODE_AF_PP    = 3,   /* 复用推挽 */
    ZC_GPIO_MODE_AF_OD    = 4,   /* 复用开漏 */
    ZC_GPIO_MODE_ANALOG   = 5,
} zc_gpio_mode_t;

typedef enum {
    ZC_GPIO_PULL_NONE = 0,
    ZC_GPIO_PULL_UP   = 1,
    ZC_GPIO_PULL_DOWN = 2,
} zc_gpio_pull_t;

typedef enum {
    ZC_GPIO_SPEED_LOW    = 0,
    ZC_GPIO_SPEED_MEDIUM = 1,
    ZC_GPIO_SPEED_HIGH   = 2,
    ZC_GPIO_SPEED_VHIGH  = 3,
} zc_gpio_speed_t;

/* 由各芯片 drv/drv_gpio.c 实现 */
int zc_gpio_init(uint32_t pin, zc_gpio_mode_t mode, zc_gpio_pull_t pull, zc_gpio_speed_t speed);
int zc_gpio_deinit(uint32_t pin);
int zc_gpio_write(uint32_t pin, uint8_t level);
int zc_gpio_read(uint32_t pin);
int zc_gpio_toggle(uint32_t pin);

#endif /* __ZC_GPIO_API_H */
