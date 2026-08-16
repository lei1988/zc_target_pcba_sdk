#include "esp32c3_regs.h"
#include <stdint.h>

/* ZC SDK GPIO API 类型定义 */
typedef enum { ZC_GPIO_MODE_INPUT, ZC_GPIO_MODE_OUT_PP, ZC_GPIO_MODE_OUT_OD, ZC_GPIO_MODE_AF_PP, ZC_GPIO_MODE_AF_OD, ZC_GPIO_MODE_ANALOG } zc_gpio_mode_t;
typedef enum { ZC_GPIO_PULL_NONE, ZC_GPIO_PULL_UP, ZC_GPIO_PULL_DOWN } zc_gpio_pull_t;
typedef enum { ZC_GPIO_SPEED_LOW, ZC_GPIO_SPEED_MEDIUM, ZC_GPIO_SPEED_HIGH, ZC_GPIO_SPEED_VHIGH } zc_gpio_speed_t;

int zc_gpio_init(uint32_t pin, zc_gpio_mode_t mode, zc_gpio_pull_t pull, zc_gpio_speed_t speed)
{
    (void)mode; (void)pull; (void)speed;
    if (pin >= 22) return -1;  /* ESP32-C3 has 22 GPIO pins */
    REG_WRITE(GPIO_EN_W1TS_ADDR(0), (1 << pin));
    return 0;
}

int zc_gpio_deinit(uint32_t pin) {
    if (pin >= 22) return -1;
    REG_WRITE(GPIO_EN_W1TC_ADDR(0), (1 << pin));
    return 0;
}

int zc_gpio_write(uint32_t pin, uint8_t level) {
    if (pin >= 22) return -1;
    if (level) REG_WRITE(GPIO_W1TS_ADDR(0), (1 << pin));
    else REG_WRITE(GPIO_W1TC_ADDR(0), (1 << pin));
    return 0;
}

int zc_gpio_read(uint32_t pin) {
    if (pin >= 22) return -1;
    return (REG_READ(GPIO_IN_ADDR(0)) & (1 << pin)) ? 1 : 0;
}

int zc_gpio_toggle(uint32_t pin) {
    int v = zc_gpio_read(pin);
    return zc_gpio_write(pin, !v);
}
