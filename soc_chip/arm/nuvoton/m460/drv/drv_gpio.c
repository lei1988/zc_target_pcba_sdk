#include "zc_gpio_api.h"
#include "m460.h"

#ifdef BSP_USING_GPIO

/* Port 索引 → GPIO_T* */
static GPIO_T * const s_port_map[] =
{
    PA, PB, PC, PD, PE, PF
};

/* 使能对应 Port 时钟 */
static void gpio_clk_enable(uint32_t port)
{
    switch (port)
    {
    case 0: CLK_EnableModuleClock(GPA_MODULE); break;
    case 1: CLK_EnableModuleClock(GPB_MODULE); break;
    case 2: CLK_EnableModuleClock(GPC_MODULE); break;
    case 3: CLK_EnableModuleClock(GPD_MODULE); break;
    case 4: CLK_EnableModuleClock(GPE_MODULE); break;
    case 5: CLK_EnableModuleClock(GPF_MODULE); break;
    default: break;
    }
}

/* ZC 模式 → Nuvoton GPIO 模式 */
static const uint32_t s_mode_map[] =
{
    GPIO_MODE_INPUT,        /* ZC_GPIO_MODE_INPUT  */
    GPIO_MODE_OUTPUT,       /* ZC_GPIO_MODE_OUT_PP */
    GPIO_MODE_OPEN_DRAIN,   /* ZC_GPIO_MODE_OUT_OD */
    GPIO_MODE_OUTPUT,       /* ZC_GPIO_MODE_AF_PP  */
    GPIO_MODE_OPEN_DRAIN,   /* ZC_GPIO_MODE_AF_OD  */
    GPIO_MODE_INPUT,        /* ZC_GPIO_MODE_ANALOG */
};

/* ZC 上拉 → Nuvoton 上拉 */
static const uint32_t s_pull_map[] =
{
    GPIO_PUSEL_DISABLE,     /* ZC_GPIO_PULL_NONE */
    GPIO_PUSEL_PULL_UP,     /* ZC_GPIO_PULL_UP   */
    GPIO_PUSEL_PULL_DOWN,   /* ZC_GPIO_PULL_DOWN */
};

int zc_gpio_init(uint32_t pin, zc_gpio_mode_t mode, zc_gpio_pull_t pull, zc_gpio_speed_t speed)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if (port >= sizeof(s_port_map) / sizeof(s_port_map[0])) return -1;

    gpio_clk_enable(port);

    GPIO_T *gpio = s_port_map[port];

    /* 设置 GPIO 模式 */
    GPIO_SetMode(gpio, (uint32_t)(1u << num), s_mode_map[mode]);

    /* 设置上拉/下拉 */
    GPIO_SetPullCfg(gpio, (uint32_t)(1u << num), s_pull_map[pull]);

    /* 设置 slew rate（速度） */
    if (speed == ZC_GPIO_SPEED_VHIGH)
    {
        GPIO_SetSlewCfg(gpio, (uint32_t)(1u << num), GPIO_SLEWCTL_FAST);
    }
    else
    {
        GPIO_SetSlewCfg(gpio, (uint32_t)(1u << num), GPIO_SLEWCTL_NORMAL);
    }

    /* 根据模式使能输入/输出 */
    if (mode == ZC_GPIO_MODE_INPUT || mode == ZC_GPIO_MODE_ANALOG)
    {
        GPIO_SetInputEn(gpio, (uint32_t)(1u << num), TRUE);
        GPIO_SetOutputEn(gpio, (uint32_t)(1u << num), FALSE);
    }
    else
    {
        GPIO_SetInputEn(gpio, (uint32_t)(1u << num), FALSE);
        GPIO_SetOutputEn(gpio, (uint32_t)(1u << num), TRUE);
    }

    return 0;
}

int zc_gpio_deinit(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if (port >= sizeof(s_port_map) / sizeof(s_port_map[0])) return -1;

    GPIO_T *gpio = s_port_map[port];

    /* 复位为输入模式 */
    GPIO_SetMode(gpio, (uint32_t)(1u << num), GPIO_MODE_INPUT);
    GPIO_SetInputEn(gpio, (uint32_t)(1u << num), TRUE);
    GPIO_SetOutputEn(gpio, (uint32_t)(1u << num), FALSE);

    return 0;
}

int zc_gpio_write(uint32_t pin, uint8_t level)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if (port >= sizeof(s_port_map) / sizeof(s_port_map[0])) return -1;

    GPIO_WriteBit(s_port_map[port], (uint32_t)(1u << num), level ? 1 : 0);

    return 0;
}

int zc_gpio_read(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if (port >= sizeof(s_port_map) / sizeof(s_port_map[0])) return -1;

    return (int)GPIO_ReadBit(s_port_map[port], (uint32_t)(1u << num));
}

int zc_gpio_toggle(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if (port >= sizeof(s_port_map) / sizeof(s_port_map[0])) return -1;

    GPIO_ToggleBit(s_port_map[port], (uint32_t)(1u << num));

    return 0;
}

#endif /* BSP_USING_GPIO */
