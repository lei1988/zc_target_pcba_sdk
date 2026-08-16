#include "esp32s2_regs.h"
#include "zc_gpio_api.h"
#include <stdint.h>

/* IO_MUX 寄存器（每个 GPIO 偏移 4 字节，基址 0x60009000+4 = GPIO0）*/
#define IO_MUX_GPIO(n)  (0x60009004 + (n) * 4)

/* IO_MUX 位域（来自 ESP-IDF io_mux_reg.h） */
#define FUN_PD       (1 << 7)
#define FUN_PU       (1 << 8)
#define FUN_IE       (1 << 9)
#define MCU_SEL_S    12
#define FUN_DRV_S    10
#define FILTER_EN    (1 << 15)

int zc_gpio_init(uint32_t pin, zc_gpio_mode_t mode, zc_gpio_pull_t pull, zc_gpio_speed_t speed)
{
    uint32_t iomux;
    if (pin >= 49) return -1;

    iomux = REG_READ(IO_MUX_GPIO(pin));
    iomux &= ~((7 << 12) | FUN_PU | FUN_PD | FUN_IE | (3 << 10) | FILTER_EN);
    iomux |= FUN_IE;
    if (pull == ZC_GPIO_PULL_UP)   iomux |= FUN_PU;
    if (pull == ZC_GPIO_PULL_DOWN) iomux |= FUN_PD;
    if (speed == ZC_GPIO_SPEED_HIGH || speed == ZC_GPIO_SPEED_VHIGH)
        iomux |= (3 << FUN_DRV_S);
    else if (speed == ZC_GPIO_SPEED_MEDIUM)
        iomux |= (2 << FUN_DRV_S);
    else
        iomux |= (1 << FUN_DRV_S);
    REG_WRITE(IO_MUX_GPIO(pin), iomux);

    if (mode == ZC_GPIO_MODE_OUT_PP || mode == ZC_GPIO_MODE_OUT_OD)
        REG_WRITE(GPIO_ENABLE_W1TS_REG, (1 << pin));
    else
        REG_WRITE(GPIO_ENABLE_W1TC_REG, (1 << pin));
    return 0;
}

int zc_gpio_deinit(uint32_t pin) {
    if (pin >= 49) return -1;
    REG_WRITE(GPIO_ENABLE_W1TC_REG, (1 << pin));
    return 0;
}

int zc_gpio_write(uint32_t pin, uint8_t level) {
    if (pin >= 49) return -1;
    if (level) REG_WRITE(GPIO_OUT_W1TS_REG, (1 << pin));
    else REG_WRITE(GPIO_OUT_W1TC_REG, (1 << pin));
    return 0;
}

int zc_gpio_read(uint32_t pin) {
    if (pin >= 49) return -1;
    return (REG_READ(GPIO_IN_REG) & (1 << pin)) ? 1 : 0;
}

int zc_gpio_toggle(uint32_t pin) {
    int v = zc_gpio_read(pin);
    return zc_gpio_write(pin, !v);
}