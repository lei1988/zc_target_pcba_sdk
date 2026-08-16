#include "zc_gpio_api.h"
#include "fsl_gpio.h"
#include "fsl_clock.h"
#include "fsl_iocon.h"
#include "fsl_reset.h"

#ifdef BSP_USING_GPIO

/* LPC546xx GPIO 只有一个 GPIO_Type 基址，port 0..5 作为索引参数 */
#define GPIO_PORT_MAX  6
static GPIO_Type * const s_gpio_base = GPIO;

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
    default: break;
    }
}

/* LPC546xx IOCON modefunc 组合: FUNC | MODE | SLEW | DIGITAL_EN */
static uint32_t s_mode_map[] = {
    IOCON_FUNC0 | IOCON_MODE_INACT | IOCON_SLEW_STANDARD | IOCON_DIGITAL_EN,  /* ZC_GPIO_MODE_INPUT */
    IOCON_FUNC0 | IOCON_MODE_INACT | IOCON_SLEW_STANDARD | IOCON_DIGITAL_EN,  /* ZC_GPIO_MODE_OUT_PP */
    IOCON_FUNC0 | IOCON_MODE_INACT | IOCON_SLEW_STANDARD | IOCON_DIGITAL_EN,  /* ZC_GPIO_MODE_OUT_OD */
    IOCON_FUNC0 | IOCON_MODE_INACT | IOCON_SLEW_STANDARD | IOCON_DIGITAL_EN,  /* ZC_GPIO_MODE_AF_PP  */
    IOCON_FUNC0 | IOCON_MODE_INACT | IOCON_SLEW_STANDARD | IOCON_DIGITAL_EN,  /* ZC_GPIO_MODE_AF_OD  */
    IOCON_FUNC0 | IOCON_MODE_INACT | IOCON_SLEW_STANDARD | IOCON_ANALOG_EN,   /* ZC_GPIO_MODE_ANALOG */
};

/* ZC pull mode → IOCON pull mode */
static const uint32_t s_pull_map[] = {
    IOCON_MODE_INACT,     /* ZC_GPIO_PULL_NONE */
    IOCON_MODE_PULLUP,    /* ZC_GPIO_PULL_UP   */
    IOCON_MODE_PULLDOWN,  /* ZC_GPIO_PULL_DOWN */
};

/* ZC speed mode → IOCON speed */
static const uint32_t s_speed_map[] = {
    IOCON_SLEW_STANDARD,  /* ZC_GPIO_SPEED_LOW    */
    IOCON_SLEW_STANDARD,  /* ZC_GPIO_SPEED_MEDIUM */
    IOCON_SLEW_FAST,      /* ZC_GPIO_SPEED_HIGH   */
    IOCON_SLEW_FAST,      /* ZC_GPIO_SPEED_VHIGH  */
};

/* ZC GPIO mode → GPIO direction */
static gpio_pin_direction_t s_dir_map[] = {
    kGPIO_DigitalInput,   /* ZC_GPIO_MODE_INPUT  */
    kGPIO_DigitalOutput,  /* ZC_GPIO_MODE_OUT_PP */
    kGPIO_DigitalOutput,  /* ZC_GPIO_MODE_OUT_OD */
    kGPIO_DigitalOutput,  /* ZC_GPIO_MODE_AF_PP  */
    kGPIO_DigitalOutput,  /* ZC_GPIO_MODE_AF_OD  */
    kGPIO_DigitalInput,   /* ZC_GPIO_MODE_ANALOG */
};

int zc_gpio_init(uint32_t pin, zc_gpio_mode_t mode, zc_gpio_pull_t pull, zc_gpio_speed_t speed)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if (port >= GPIO_PORT_MAX) return -1;

    gpio_clk_enable(port);

    /* 配置 IOCON（引脚功能、上下拉、驱动能力、模拟/数字） */
    uint32_t modefunc = IOCON_FUNC0 | s_pull_map[pull] | s_speed_map[speed];
    if (mode == ZC_GPIO_MODE_ANALOG) {
        modefunc |= IOCON_ANALOG_EN;
    } else {
        modefunc |= IOCON_DIGITAL_EN;
    }
    IOCON_PinMuxSet(IOCON, port, num, modefunc);

    /* 配置 GPIO 方向 */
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

    /* 复位为默认模拟输入 */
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
