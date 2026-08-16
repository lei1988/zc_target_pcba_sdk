/**
 * @file    drv_gpio.c
 * @brief   GPIO 外设驱动（GD32E50x, Cortex-M4）
 *
 * @author  zc_team
 * @date    2026-08-14
 * @version v1.0
 *
 * 使用 GD32 标准库 API 实现 zc_gpio_api.h 接口。
 * GD32E50x 支持 GPIOA ~ GPIOG 共 7 个 Port。
 * API 风格：gpio_init() 模式（Legacy GD32 标准库）
 */

#include "gd32e50x.h"
#include "zc_gpio_api.h"

#ifdef BSP_USING_GPIO

/*======================== 私有常量 ================================*/

/** @brief Port 数量：GD32E50x 支持 A~G 共 7 个 Port */
#define GPIO_PORT_MAX  7

/*======================== 私有变量 ================================*/

/** @brief Port 索引 → GPIO 基址映射表 */
static uint32_t const s_port_map[] = {
    GPIOA, GPIOB, GPIOC, GPIOD, GPIOE, GPIOF, GPIOG,
};

/*======================== 私有函数 ================================*/

/**
 * @brief   使能指定 Port 的时钟
 *
 * @param   port  Port 索引（A=0, B=1, ...）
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
    case 3:
        rcu_periph_clock_enable(RCU_GPIOD);
        break;
    case 4:
        rcu_periph_clock_enable(RCU_GPIOE);
        break;
    case 5:
        rcu_periph_clock_enable(RCU_GPIOF);
        break;
    case 6:
        rcu_periph_clock_enable(RCU_GPIOG);
        break;
    default:
        break;
    }
}

/*==================== 枚举 → GD32 常量映射表 =======================*/

/** @brief GPIO 模式 → GD32 常量（GD32E50x 使用 gpio_init 模式码） */
static const uint32_t s_mode_map[] = {
    GPIO_MODE_IN_FLOATING,   /**< ZC_GPIO_MODE_INPUT  - 浮空输入 */
    GPIO_MODE_OUT_PP,        /**< ZC_GPIO_MODE_OUT_PP */
    GPIO_MODE_OUT_OD,        /**< ZC_GPIO_MODE_OUT_OD */
    GPIO_MODE_AF_PP,         /**< ZC_GPIO_MODE_AF_PP  */
    GPIO_MODE_AF_OD,         /**< ZC_GPIO_MODE_AF_OD  */
    GPIO_MODE_AIN,           /**< ZC_GPIO_MODE_ANALOG */
};

/** @brief 上下拉 → GD32 常量（在 mode 中编码：IPU/IPD） */
static const uint32_t s_pull_mode_map[3][2] = {
    {GPIO_MODE_IN_FLOATING, GPIO_MODE_OUT_PP},   /**< NONE 输入/输出 */
    {GPIO_MODE_IPU,         GPIO_MODE_OUT_PP},    /**< PULL_UP */
    {GPIO_MODE_IPD,         GPIO_MODE_OUT_PP},    /**< PULL_DOWN */
};

/** @brief 速度等级 → GD32 常量 */
static const uint32_t s_speed_map[] = {
    GPIO_OSPEED_2MHZ,        /**< ZC_GPIO_SPEED_LOW    */
    GPIO_OSPEED_10MHZ,       /**< ZC_GPIO_SPEED_MEDIUM */
    GPIO_OSPEED_50MHZ,       /**< ZC_GPIO_SPEED_HIGH   */
    GPIO_OSPEED_MAX,         /**< ZC_GPIO_SPEED_VHIGH  → MAX */
};

/*======================== 接口实现 ================================*/

/**
 * @brief   初始化 GPIO 引脚
 *
 * @param   pin    引脚编号（ZC_PA0 ~ ZC_PG15）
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

    if (port >= GPIO_PORT_MAX) {
        return -1;
    }

    gpio_clk_enable_static(port);

    /* GD32E50x 使用 gpio_init API */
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

    if (port >= GPIO_PORT_MAX) {
        return -1;
    }

    /* 复位为浮空输入 */
    gpio_init(s_port_map[port], GPIO_MODE_IN_FLOATING, GPIO_OSPEED_2MHZ,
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

    if (port >= GPIO_PORT_MAX) {
        return -1;
    }

    if (level) {
        gpio_bit_set(s_port_map[port], (uint32_t)(1u << num));
    } else {
        gpio_bit_reset(s_port_map[port], (uint32_t)(1u << num));
    }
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

    if (port >= GPIO_PORT_MAX) {
        return -1;
    }

    return (int)gpio_input_bit_get(s_port_map[port], (uint32_t)(1u << num));
}

/**
 * @brief   翻转 GPIO 输出电平（读取 OCTL 并异或）
 *
 * @param   pin  引脚编号
 * @return  0=成功，-1=失败
 */
int zc_gpio_toggle(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);
    uint32_t pin_mask = (uint32_t)(1u << num);

    if (port >= GPIO_PORT_MAX) {
        return -1;
    }

    /* GD32E50x 无 gpio_bit_toggle，手动翻转 OCTL */
    uint32_t octl = GPIO_OCTL(s_port_map[port]);
    if (octl & pin_mask) {
        GPIO_BOP(s_port_map[port]) = pin_mask << 16U;  /* reset via BOP[16:31] */
    } else {
        GPIO_BOP(s_port_map[port]) = pin_mask;  /* set */
    }
    return 0;
}

#endif /* BSP_USING_GPIO */
