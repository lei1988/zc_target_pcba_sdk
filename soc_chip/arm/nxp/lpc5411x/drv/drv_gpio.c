#include "zc_gpio_api.h"
#include "fsl_gpio.h"
#include "fsl_clock.h"
#include "fsl_iocon.h"
#include "fsl_reset.h"

#ifdef BSP_USING_GPIO

#define GPIO_PORT_MAX  2
static GPIO_Type * const s_gpio_base = GPIO;

static void gpio_clk_enable(uint32_t port)
{
    switch (port) {
    case 0: CLOCK_EnableClock(kCLOCK_Gpio0); break;
    case 1: CLOCK_EnableClock(kCLOCK_Gpio1); break;
    default: break;
    }
}

static const uint32_t s_pull_map[] = {
    IOCON_MODE_INACT,     /* ZC_GPIO_PULL_NONE */
    IOCON_MODE_PULLUP,    /* ZC_GPIO_PULL_UP   */
    IOCON_MODE_PULLDOWN,  /* ZC_GPIO_PULL_DOWN */
};

static const uint32_t s_speed_map[] = {
    IOCON_SLEW_STANDARD,  /* ZC_GPIO_SPEED_LOW    */
    IOCON_SLEW_STANDARD,  /* ZC_GPIO_SPEED_MEDIUM */
    IOCON_SLEW_FAST,      /* ZC_GPIO_SPEED_HIGH   */
    IOCON_SLEW_FAST,      /* ZC_GPIO_SPEED_VHIGH  */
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

    uint32_t modefunc = IOCON_FUNC0 | s_pull_map[pull] | s_speed_map[speed];
    if (mode == ZC_GPIO_MODE_ANALOG) {
        modefunc |= IOCON_ANALOG_EN;
    } else {
        modefunc |= IOCON_DIGITAL_EN;
    }
    IOCON_PinMuxSet(IOCON, port, num, modefunc);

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

    IOCON_PinMuxSet(IOCON, port, num, IOCON_FUNC0 | IOCON_MODE_INACT | IOCON_ANALOG_EN);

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
