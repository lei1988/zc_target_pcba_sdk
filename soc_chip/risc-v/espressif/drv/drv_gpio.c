#include "zc_gpio_api.h"
#if defined(BSP_USING_GPIO) && defined(SOC_ESPRESSIF_RISCV)
#include "driver/gpio.h"

int zc_gpio_init(uint32_t pin, zc_gpio_mode_t mode,
                 zc_gpio_pull_t pull, zc_gpio_speed_t speed)
{
    gpio_config_t cfg = {0};
    cfg.pin_bit_mask = (1ULL << pin);
    cfg.mode = (mode == ZC_GPIO_MODE_INPUT) ? GPIO_MODE_INPUT :
               (mode == ZC_GPIO_MODE_OUT_PP) ? GPIO_MODE_OUTPUT :
               (mode == ZC_GPIO_MODE_OUT_OD) ? GPIO_MODE_OUTPUT_OD : GPIO_MODE_INPUT;
    cfg.pull_up_en = (pull == ZC_GPIO_PULL_UP) ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE;
    cfg.pull_down_en = (pull == ZC_GPIO_PULL_DOWN) ? GPIO_PULLDOWN_ENABLE : GPIO_PULLDOWN_DISABLE;
    cfg.intr_type = GPIO_INTR_DISABLE;
    return gpio_config(&cfg);
}
int zc_gpio_deinit(uint32_t pin) { gpio_reset_pin(pin); return 0; }
int zc_gpio_write(uint32_t pin, uint8_t level) { gpio_set_level(pin, level); return 0; }
int zc_gpio_read(uint32_t pin) { return gpio_get_level(pin); }
int zc_gpio_toggle(uint32_t pin) { gpio_set_level(pin, !gpio_get_level(pin)); return 0; }
#endif