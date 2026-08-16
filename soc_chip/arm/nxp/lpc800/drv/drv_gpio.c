#include "zc_gpio_api.h"
#include "fsl_gpio.h"
#include "fsl_clock.h"
#include "fsl_iocon.h"
#include "fsl_reset.h"

#ifdef BSP_USING_GPIO

/* LPC824 GPIO 仅 port 0 */
#define GPIO_PORT_MAX  1
static GPIO_Type * const s_gpio_base = GPIO;

static void gpio_clk_enable(uint32_t port)
{
    switch (port) {
    case 0: CLOCK_EnableClock(kCLOCK_Gpio0); break;
    default: break;
    }
}

static const uint32_t s_pull_map[] = {
    IOCON_MODE_INACT,     /* ZC_GPIO_PULL_NONE */
    IOCON_MODE_PULLUP,    /* ZC_GPIO_PULL_UP   */
    IOCON_MODE_PULLDOWN,  /* ZC_GPIO_PULL_DOWN */
};

static gpio_pin_direction_t s_dir_map[] = {
    kGPIO_DigitalInput,
    kGPIO_DigitalOutput,
    kGPIO_DigitalOutput,
    kGPIO_DigitalOutput,
    kGPIO_DigitalOutput,
    kGPIO_DigitalInput,
};

int zc_gpio_init(uint32_t pin, zc_gpio_mode_t mode, zc_gpio_pull_t pull, zc_gpio_speed_t speed)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if (port >= GPIO_PORT_MAX) return -1;

    gpio_clk_enable(port);

    /* LPC824 IOCON: 无 FUNC 字段，仅 MODE 上下拉 */
    uint32_t modefunc = s_pull_map[pull];
    IOCON_PinMuxSet(IOCON, (uint8_t)((port << 5) | num), modefunc);

    gpio_pin_config_t gpio_cfg = {
        .pinDirection = s_dir_map[mode],
        .outputLogic  = 0,
    };
    GPIO_PinInit(s_gpio_base, port, num, &gpio_cfg);

    return 0;
}

int zc_gpio_deinit(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if (port >= GPIO_PORT_MAX) return -1;

    IOCON_PinMuxSet(IOCON, (uint8_t)((port << 5) | num), IOCON_MODE_INACT);

    gpio_pin_config_t cfg = {
        .pinDirection = kGPIO_DigitalInput,
        .outputLogic  = 0,
    };
    GPIO_PinInit(s_gpio_base, port, num, &cfg);
    return 0;
}

int zc_gpio_write(uint32_t pin, uint8_t level)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if (port >= GPIO_PORT_MAX) return -1;

    GPIO_PinWrite(s_gpio_base, port, num, level ? 1U : 0U);
    return 0;
}

int zc_gpio_read(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if (port >= GPIO_PORT_MAX) return -1;

    return (int)GPIO_PinRead(s_gpio_base, port, num);
}

int zc_gpio_toggle(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if (port >= GPIO_PORT_MAX) return -1;

    GPIO_PortToggle(s_gpio_base, port, 1UL << num);
    return 0;
}

#endif /* BSP_USING_GPIO */
