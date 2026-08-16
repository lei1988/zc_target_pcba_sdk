/**
 * @file    drv_gpio.c
 * @brief   GPIO 外设驱动（GD32VF10x, RISC-V）
 *
 * @author  zc_team
 * @date    2026-07-19
 * @version v1.0
 *
 * 使用 GD32VF103 标准库 API 实现 zc_gpio_api.h 接口。
 * GD32VF103 支持 GPIOA ~ GPIOE 共 5 个 Port。
 * API 风格：gpio_init() 模式（Legacy GD32 标准库）
 */

#include "gd32vf103.h"
#include "zc_gpio_api.h"

#ifdef BSP_USING_GPIO

#define GPIO_PORT_MAX  5

static uint32_t const s_port_map[] = {
    GPIOA, GPIOB, GPIOC, GPIOD, GPIOE,
};

static void gpio_clk_enable_static(uint32_t port)
{
    switch (port) {
    case 0: rcu_periph_clock_enable(RCU_GPIOA); break;
    case 1: rcu_periph_clock_enable(RCU_GPIOB); break;
    case 2: rcu_periph_clock_enable(RCU_GPIOC); break;
    case 3: rcu_periph_clock_enable(RCU_GPIOD); break;
    case 4: rcu_periph_clock_enable(RCU_GPIOE); break;
    default: break;
    }
}

/** @brief GPIO 模式 → GD32 常量 */
static const uint32_t s_mode_map[] = {
    GPIO_MODE_IN_FLOATING,
    GPIO_MODE_OUT_PP,
    GPIO_MODE_OUT_OD,
    GPIO_MODE_AF_PP,
    GPIO_MODE_AF_OD,
    GPIO_MODE_AIN,
};

/** @brief 上下拉 → mode 映射 */
static const uint32_t s_pull_mode_map[3][2] = {
    {GPIO_MODE_IN_FLOATING, GPIO_MODE_OUT_PP},
    {GPIO_MODE_IPU,         GPIO_MODE_OUT_PP},
    {GPIO_MODE_IPD,         GPIO_MODE_OUT_PP},
};

/** @brief 速度等级 → GD32 常量 */
static const uint32_t s_speed_map[] = {
    GPIO_OSPEED_2MHZ,
    GPIO_OSPEED_10MHZ,
    GPIO_OSPEED_50MHZ,
    GPIO_OSPEED_50MHZ,
};

int zc_gpio_init(uint32_t pin, zc_gpio_mode_t mode,
                 zc_gpio_pull_t pull, zc_gpio_speed_t speed)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if (port >= GPIO_PORT_MAX) return -1;

    gpio_clk_enable_static(port);

    uint32_t gpio_mode;
    if (mode == ZC_GPIO_MODE_INPUT) {
        gpio_mode = s_pull_mode_map[pull][0];
    } else {
        gpio_mode = s_mode_map[mode];
    }
    gpio_init(s_port_map[port], gpio_mode, s_speed_map[speed],
              (uint32_t)(1u << num));
    return 0;
}

int zc_gpio_deinit(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);
    if (port >= GPIO_PORT_MAX) return -1;
    gpio_init(s_port_map[port], GPIO_MODE_IN_FLOATING, GPIO_OSPEED_2MHZ,
              (uint32_t)(1u << num));
    return 0;
}

int zc_gpio_write(uint32_t pin, uint8_t level)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);
    if (port >= GPIO_PORT_MAX) return -1;
    if (level) {
        gpio_bit_set(s_port_map[port], (uint32_t)(1u << num));
    } else {
        gpio_bit_reset(s_port_map[port], (uint32_t)(1u << num));
    }
    return 0;
}

int zc_gpio_read(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);
    if (port >= GPIO_PORT_MAX) return -1;
    return (int)gpio_input_bit_get(s_port_map[port], (uint32_t)(1u << num));
}

int zc_gpio_toggle(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);
    uint32_t pin_mask = (uint32_t)(1u << num);
    if (port >= GPIO_PORT_MAX) return -1;

    /* 读取 OCTL 并翻转 */
    uint32_t octl = GPIO_OCTL(s_port_map[port]);
    if (octl & pin_mask) {
        GPIO_BOP(s_port_map[port]) = pin_mask;
    } else {
        GPIO_BOP(s_port_map[port]) = pin_mask << 16U;
    }
    return 0;
}

#endif /* BSP_USING_GPIO */
