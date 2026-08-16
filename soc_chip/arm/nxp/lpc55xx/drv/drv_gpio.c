#include "zc_gpio_api.h"
#include "fsl_gpio.h"
#include "fsl_clock.h"
#include "fsl_iocon.h"

#ifdef BSP_USING_GPIO

/* LPC55xx GPIO port base addresses */
static GPIO_Type * const s_port_map[] = {
    GPIO0, GPIO1, GPIO2, GPIO3, GPIO4, GPIO5, GPIO6, GPIO7
};

/* 使能对应 Port 时钟 */
static void gpio_clk_enable(uint32_t port)
{
    switch (port) {
    case 0: CLOCK_EnableClock(kCLOCK_Gpio0); break;
    case 1: CLOCK_EnableClock(kCLOCK_Gpio1); break;
    case 2: CLOCK_EnableClock(kCLOCK_Gpio2); break;
    case 3: CLOCK_EnableClock(kCLOCK_Gpio3); break;
    case 4: CLOCK_EnableClock(kCLOCK_Gpio4); break;
    case 5: CLOCK_EnableClock(kCLOCK_Gpio5); break;
    case 6: CLOCK_EnableClock(kCLOCK_Gpio6); break;
    case 7: CLOCK_EnableClock(kCLOCK_Gpio7); break;
    default: break;
    }
}

/* ZC GPIO mode → NXP GPIO direction + IOCON mode */
static gpio_pin_direction_t s_dir_map[] = {
    kGPIO_DigitalInput,   /* ZC_GPIO_MODE_INPUT  */
    kGPIO_DigitalOutput,  /* ZC_GPIO_MODE_OUT_PP */
    kGPIO_DigitalOutput,  /* ZC_GPIO_MODE_OUT_OD */
    kGPIO_DigitalOutput,  /* ZC_GPIO_MODE_AF_PP  */
    kGPIO_DigitalOutput,  /* ZC_GPIO_MODE_AF_OD  */
    kGPIO_DigitalInput,   /* ZC_GPIO_MODE_ANALOG */
};

/* ZC pull mode → IOCON pull mode */
static const uint32_t s_pull_map[] = {
    IOCON_NO_PULL,       /* ZC_GPIO_PULL_NONE */
    IOCON_PULL_UP,       /* ZC_GPIO_PULL_UP   */
    IOCON_PULL_DOWN,     /* ZC_GPIO_PULL_DOWN */
};

/* ZC speed mode → IOCON speed */
static const uint32_t s_speed_map[] = {
    IOCON_SLEW_STANDARD,  /* ZC_GPIO_SPEED_LOW    */
    IOCON_SLEW_STANDARD,  /* ZC_GPIO_SPEED_MEDIUM */
    IOCON_SLEW_FAST,      /* ZC_GPIO_SPEED_HIGH   */
    IOCON_SLEW_FAST,      /* ZC_GPIO_SPEED_VHIGH  */
};

int zc_gpio_init(uint32_t pin, zc_gpio_mode_t mode, zc_gpio_pull_t pull, zc_gpio_speed_t speed)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if (port >= sizeof(s_port_map) / sizeof(s_port_map[0])) return -1;

    gpio_clk_enable(port);

    /* 配置 IOCON（引脚功能、上下拉、驱动能力） */
    iocon_pin_config_t iocon_cfg = {
        .func       = IOCON_FUNC0,          /* 默认 GPIO 功能 */
        .mode       = s_pull_map[pull],
        .slew       = s_speed_map[speed],
        .input      = IOCON_INPUT_DISABLE,
        .pull_sel   = IOCON_PULL_SEL_0,
        .open_drain = (mode == ZC_GPIO_MODE_OUT_OD || mode == ZC_GPIO_MODE_AF_OD)
                        ? IOCON_OPEN_DRAIN_ENABLE : IOCON_OPEN_DRAIN_DISABLE,
    };
    IOCON_PinMuxSet(IOCON, port, num, &iocon_cfg);

    /* 配置 GPIO 方向 */
    gpio_pin_config_t gpio_cfg = {
        .pinDirection = s_dir_map[mode],
        .outputLogic  = 0,
    };
    GPIO_PinInit(s_port_map[port], num, &gpio_cfg);

    return 0;
}

int zc_gpio_deinit(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if (port >= sizeof(s_port_map) / sizeof(s_port_map[0])) return -1;

    /* 复位为默认模拟输入 */
    gpio_pin_config_t cfg = {
        .pinDirection = kGPIO_DigitalInput,
        .outputLogic  = 0,
    };
    GPIO_PinInit(s_port_map[port], num, &cfg);
    return 0;
}

int zc_gpio_write(uint32_t pin, uint8_t level)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if (port >= sizeof(s_port_map) / sizeof(s_port_map[0])) return -1;

    GPIO_PinWrite(s_port_map[port], num, level ? 1U : 0U);
    return 0;
}

int zc_gpio_read(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if (port >= sizeof(s_port_map) / sizeof(s_port_map[0])) return -1;

    return (int)GPIO_PinRead(s_port_map[port], num);
}

int zc_gpio_toggle(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if (port >= sizeof(s_port_map) / sizeof(s_port_map[0])) return -1;

    GPIO_PinToggle(s_port_map[port], num);
    return 0;
}

#endif /* BSP_USING_GPIO */
