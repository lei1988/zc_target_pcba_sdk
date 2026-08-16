#include "zc_gpio_api.h"
#include "stm32f2xx_hal.h"

#ifdef BSP_USING_GPIO

/* Port 索引 → GPIO_TypeDef* */
static GPIO_TypeDef * const s_port_map[] = {
    GPIOA, GPIOB, GPIOC, GPIOD, GPIOE,
    GPIOF, GPIOG, GPIOH, GPIOI
};

/* 使能对应 Port 时钟 */
static void gpio_clk_enable(uint32_t port)
{
    switch (port) {
    case 0: __HAL_RCC_GPIOA_CLK_ENABLE(); break;
    case 1: __HAL_RCC_GPIOB_CLK_ENABLE(); break;
    case 2: __HAL_RCC_GPIOC_CLK_ENABLE(); break;
    case 3: __HAL_RCC_GPIOD_CLK_ENABLE(); break;
    case 4: __HAL_RCC_GPIOE_CLK_ENABLE(); break;
    case 5: __HAL_RCC_GPIOF_CLK_ENABLE(); break;
    case 6: __HAL_RCC_GPIOG_CLK_ENABLE(); break;
    case 7: __HAL_RCC_GPIOH_CLK_ENABLE(); break;
    case 8: __HAL_RCC_GPIOI_CLK_ENABLE(); break;
    default: break;
    }
}

static const uint32_t s_mode_map[] = {
    GPIO_MODE_INPUT,
    GPIO_MODE_OUTPUT_PP,
    GPIO_MODE_OUTPUT_OD,
    GPIO_MODE_AF_PP,
    GPIO_MODE_AF_OD,
    GPIO_MODE_ANALOG,
};

static const uint32_t s_pull_map[] = {
    GPIO_NOPULL, GPIO_PULLUP, GPIO_PULLDOWN
};

static const uint32_t s_speed_map[] = {
    GPIO_SPEED_FREQ_LOW,
    GPIO_SPEED_FREQ_MEDIUM,
    GPIO_SPEED_FREQ_HIGH,
    GPIO_SPEED_FREQ_VERY_HIGH,
};

int zc_gpio_init(uint32_t pin, zc_gpio_mode_t mode, zc_gpio_pull_t pull, zc_gpio_speed_t speed)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if (port >= sizeof(s_port_map) / sizeof(s_port_map[0])) return -1;

    gpio_clk_enable(port);

    GPIO_InitTypeDef cfg = {0};
    cfg.Pin   = (uint16_t)(1u << num);
    cfg.Mode  = s_mode_map[mode];
    cfg.Pull  = s_pull_map[pull];
    cfg.Speed = s_speed_map[speed];
    HAL_GPIO_Init(s_port_map[port], &cfg);
    return 0;
}

int zc_gpio_deinit(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);
    if (port >= sizeof(s_port_map) / sizeof(s_port_map[0])) return -1;
    HAL_GPIO_DeInit(s_port_map[port], (uint16_t)(1u << num));
    return 0;
}

int zc_gpio_write(uint32_t pin, uint8_t level)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);
    if (port >= sizeof(s_port_map) / sizeof(s_port_map[0])) return -1;
    HAL_GPIO_WritePin(s_port_map[port], (uint16_t)(1u << num),
                      level ? GPIO_PIN_SET : GPIO_PIN_RESET);
    return 0;
}

int zc_gpio_read(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);
    if (port >= sizeof(s_port_map) / sizeof(s_port_map[0])) return -1;
    return (int)HAL_GPIO_ReadPin(s_port_map[port], (uint16_t)(1u << num));
}

int zc_gpio_toggle(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);
    if (port >= sizeof(s_port_map) / sizeof(s_port_map[0])) return -1;
    HAL_GPIO_TogglePin(s_port_map[port], (uint16_t)(1u << num));
    return 0;
}

#endif /* BSP_USING_GPIO */
