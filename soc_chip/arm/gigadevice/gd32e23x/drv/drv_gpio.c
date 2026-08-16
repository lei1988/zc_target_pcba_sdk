/**
 * @file    drv_gpio.c
 * @brief   GPIO 外设驱动（GD32E23x）
 *
 * @author  zc_team
 * @date    2026-08-14
 * @version v1.0
 *
 * 使用 GD32 标准库 API 实现 zc_gpio_api.h 接口。
 * GD32E23x 只有 GPIOA / GPIOB / GPIOC / GPIOF 共 4 个 Port（没有 GPIOD/GPIOE）。
 *
 * zc_pin_def.h 中的引脚编码是芯片无关的线性索引：A=0,B=1,C=2,D=3,E=4,F=5,...
 * 为了保持与其他 GD32 系列一致的索引方式（不需要在 zc_pin_def.h 里为每个芯片
 * 单独定义一套编号），这里把 s_port_map 开到 6 项（覆盖 A..F），D(3)/E(4) 两个
 * 索引在 GD32E23x 上不存在，对应的表项仅作占位（值为 0，从不会被解引用），
 * gpio_port_valid_static() 会在使用前拒绝这两个索引。
 */

#include "gd32e23x.h"
#include "zc_gpio_api.h"

#ifdef BSP_USING_GPIO

/*======================== 私有常量 ================================*/

/** @brief Port 索引上限：覆盖 A(0)~F(5)，但 D(3)/E(4) 在本芯片上不存在 */
#define GPIO_PORT_MAX  6

/*======================== 私有变量 ================================*/

/**
 * @brief   Port 索引 → GPIO 基址映射表
 *
 * 索引 3(D)、4(E) 为占位值 0：GD32E23x 没有 GPIOD/GPIOE，这两项永远不会被
 * gpio_port_valid_static() 判定为合法索引，因此不会被解引用使用。
 */
static uint32_t const s_port_map[] = {
    GPIOA,      /* 0 = A */
    GPIOB,      /* 1 = B */
    GPIOC,      /* 2 = C */
    0,          /* 3 = D（不存在，占位） */
    0,          /* 4 = E（不存在，占位） */
    GPIOF,      /* 5 = F */
};

/*======================== 私有函数 ================================*/

/**
 * @brief   判断 Port 索引在 GD32E23x 上是否实际存在
 *
 * @param   port  Port 索引（A=0, B=1, C=2, D=3, E=4, F=5）
 * @return  1=存在，0=不存在或越界
 */
static int gpio_port_valid_static(uint32_t port)
{
    switch (port) {
    case 0:     /* A */
    case 1:     /* B */
    case 2:     /* C */
    case 5:     /* F */
        return 1;
    default:    /* D、E 不存在，其余越界索引也无效 */
        return 0;
    }
}

/**
 * @brief   使能指定 Port 的时钟
 *
 * @param   port  Port 索引（A=0, B=1, C=2, F=5）
 */
static void gpio_clk_enable_static(uint32_t port)
{
    switch (port) {
    case 0:
        rcu_periph_clock_enable(RCU_GPIOA);
        break;
    case 1:
        rcu_periph_clock_enable(RCU_GPIOB);
        break;
    case 2:
        rcu_periph_clock_enable(RCU_GPIOC);
        break;
    case 5:
        rcu_periph_clock_enable(RCU_GPIOF);
        break;
    default:
        /* D、E 在本芯片上不存在，无对应时钟，空操作 */
        break;
    }
}

/*==================== 枚举 → GD32 常量映射表 =======================*/

/** @brief GPIO 模式 → GD32 常量 */
static const uint32_t s_mode_map[] = {
    GPIO_MODE_INPUT,        /**< ZC_GPIO_MODE_INPUT  */
    GPIO_MODE_OUTPUT,       /**< ZC_GPIO_MODE_OUT_PP */
    GPIO_MODE_OUTPUT,       /**< ZC_GPIO_MODE_OUT_OD */
    GPIO_MODE_AF,           /**< ZC_GPIO_MODE_AF_PP  */
    GPIO_MODE_AF,           /**< ZC_GPIO_MODE_AF_OD  */
    GPIO_MODE_ANALOG,       /**< ZC_GPIO_MODE_ANALOG */
};

/** @brief 上下拉 → GD32 常量 */
static const uint32_t s_pull_map[] = {
    GPIO_PUPD_NONE,         /**< ZC_GPIO_PULL_NONE */
    GPIO_PUPD_PULLUP,       /**< ZC_GPIO_PULL_UP   */
    GPIO_PUPD_PULLDOWN,     /**< ZC_GPIO_PULL_DOWN */
};

/** @brief 速度等级 → GD32 常量 */
static const uint32_t s_speed_map[] = {
    GPIO_OSPEED_2MHZ,       /**< ZC_GPIO_SPEED_LOW    */
    GPIO_OSPEED_10MHZ,      /**< ZC_GPIO_SPEED_MEDIUM */
    GPIO_OSPEED_50MHZ,      /**< ZC_GPIO_SPEED_HIGH   */
    GPIO_OSPEED_50MHZ,      /**< ZC_GPIO_SPEED_VHIGH → 50MHz */
};

/*======================== 接口实现 ================================*/

/**
 * @brief   初始化 GPIO 引脚
 *
 * @param   pin    引脚编号
 * @param   mode   工作模式
 * @param   pull   上下拉配置
 * @param   speed  输出速度
 * @return  0=成功，-1=参数无效
 */
int zc_gpio_init(uint32_t pin, zc_gpio_mode_t mode,
                 zc_gpio_pull_t pull, zc_gpio_speed_t speed)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if ((port >= GPIO_PORT_MAX) || !gpio_port_valid_static(port)) {
        return -1;
    }

    gpio_clk_enable_static(port);

    /* 配置 GPIO 模式 */
    gpio_mode_set(s_port_map[port], s_mode_map[mode], s_pull_map[pull],
                  (uint32_t)(1u << num));

    /* 配置输出选项（速度 + 推挽/开漏） */
    if ((mode == ZC_GPIO_MODE_OUT_PP) || (mode == ZC_GPIO_MODE_OUT_OD) ||
        (mode == ZC_GPIO_MODE_AF_PP) || (mode == ZC_GPIO_MODE_AF_OD)) {
        uint32_t otype = (mode == ZC_GPIO_MODE_OUT_OD || mode == ZC_GPIO_MODE_AF_OD)
                            ? GPIO_OTYPE_OD : GPIO_OTYPE_PP;
        gpio_output_options_set(s_port_map[port], otype,
                                s_speed_map[speed],
                                (uint32_t)(1u << num));
    }

    return 0;
}

/**
 * @brief   反初始化 GPIO 引脚（恢复默认状态）
 *
 * @param   pin  引脚编号
 * @return  0=成功，-1=失败
 */
int zc_gpio_deinit(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if ((port >= GPIO_PORT_MAX) || !gpio_port_valid_static(port)) {
        return -1;
    }

    /* GD32 标准库无直接 DeInit API，复位 GPIO 配置为默认输入模式 */
    gpio_mode_set(s_port_map[port], GPIO_MODE_INPUT, GPIO_PUPD_NONE,
                  (uint32_t)(1u << num));
    return 0;
}

/**
 * @brief   设置 GPIO 输出电平
 *
 * @param   pin    引脚编号
 * @param   level  电平：0=低电平，非0=高电平
 * @return  0=成功，-1=失败
 */
int zc_gpio_write(uint32_t pin, uint8_t level)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if ((port >= GPIO_PORT_MAX) || !gpio_port_valid_static(port)) {
        return -1;
    }

    gpio_bit_write(s_port_map[port], (uint32_t)(1u << num),
                   (bit_status)(level ? SET : RESET));
    return 0;
}

/**
 * @brief   读取 GPIO 输入电平
 *
 * @param   pin  引脚编号
 * @return  0=低电平，1=高电平，-1=失败
 */
int zc_gpio_read(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if ((port >= GPIO_PORT_MAX) || !gpio_port_valid_static(port)) {
        return -1;
    }

    return (int)gpio_input_bit_get(s_port_map[port], (uint32_t)(1u << num));
}

/**
 * @brief   翻转 GPIO 输出电平
 *
 * @param   pin  引脚编号
 * @return  0=成功，-1=失败
 */
int zc_gpio_toggle(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);

    if ((port >= GPIO_PORT_MAX) || !gpio_port_valid_static(port)) {
        return -1;
    }

    gpio_bit_toggle(s_port_map[port], (uint32_t)(1u << num));
    return 0;
}

#endif /* BSP_USING_GPIO */
