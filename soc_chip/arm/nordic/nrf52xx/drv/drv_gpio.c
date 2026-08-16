/**
 * @file    drv_gpio.c
 * @brief   GPIO 外设驱动（Nordic nRF52xx 系列）
 *
 * @author  zc_team
 * @date    2026-07-19
 * @version v1.0
 *
 * 支持芯片：nRF52810 / nRF52832 / nRF52840
 *
 * 注意：
 * - Nordic GPIO 没有传统 Port 概念，使用绝对 pin 编号（0~47）
 * - nRF52810: P0.00~P0.17 (18 pins)
 * - nRF52832: P0.00~P0.31 (32 pins)
 * - nRF52840: P0.00~P0.31, P1.00~P1.15 (48 pins)
 * - 本驱动使用 zc_pin_def.h 的 ZC_PIN(port, pin) 编码，
 *   内部转换为 Nordic 绝对 pin 编号：abs_pin = port * 32 + pin
 */

/*======================== 芯片 HAL 头文件 ==========================*/
#include "nrf.h"
#include "nrf_gpio.h"

#include "zc_gpio_api.h"

#ifdef BSP_USING_GPIO

/*======================== 私有常量 ================================*/

/** @brief Nordic GPIO 最大 pin 编号 */
#if defined(NRF52840_XXAA)
#define GPIO_PIN_MAX  48
#elif defined(NRF52832_XXAA)
#define GPIO_PIN_MAX  32
#elif defined(NRF52810_XXAA)
#define GPIO_PIN_MAX  18
#else
#define GPIO_PIN_MAX  32
#endif

/*======================== 私有函数 ================================*/

/**
 * @brief   将 ZC 引脚编码转换为 Nordic 绝对 pin 编号
 *
 * @param   pin   ZC 引脚编码（ZC_PA0 ~ ZC_PH15）
 * @return  Nordic 绝对 pin 编号（0~47），无效返回 0xFF
 */
static uint8_t pin_to_nrf_static(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);
    uint32_t abs_pin = port * 32 + num;

    if (abs_pin >= GPIO_PIN_MAX) {
        return 0xFF;
    }
    return (uint8_t)abs_pin;
}

/*==================== 枚举 → Nordic 常量映射表 =======================*/

/** @brief GPIO 模式 → Nordic 输入/输出方向 */
static const uint8_t s_dir_map[] = {
    NRF_GPIO_PIN_DIR_INPUT,     /**< ZC_GPIO_MODE_INPUT   */
    NRF_GPIO_PIN_DIR_OUTPUT,    /**< ZC_GPIO_MODE_OUT_PP  */
    NRF_GPIO_PIN_DIR_OUTPUT,    /**< ZC_GPIO_MODE_OUT_OD  */
    NRF_GPIO_PIN_DIR_OUTPUT,    /**< ZC_GPIO_MODE_AF_PP   */
    NRF_GPIO_PIN_DIR_OUTPUT,    /**< ZC_GPIO_MODE_AF_OD   */
    NRF_GPIO_PIN_DIR_INPUT,     /**< ZC_GPIO_MODE_ANALOG  */
};

/** @brief 上下拉 → Nordic 常量 */
static const uint8_t s_pull_map[] = {
    NRF_GPIO_PIN_NOPULL,        /**< ZC_GPIO_PULL_NONE */
    NRF_GPIO_PIN_PULLUP,        /**< ZC_GPIO_PULL_UP   */
    NRF_GPIO_PIN_PULLDOWN,      /**< ZC_GPIO_PULL_DOWN */
};

/** @brief 驱动强度 → Nordic 常量（nRF52 使用标准驱动，忽略 speed 参数）*/
static const uint8_t s_drive_map[] = {
    NRF_GPIO_PIN_S0S1,          /**< ZC_GPIO_SPEED_LOW    */
    NRF_GPIO_PIN_S0S1,          /**< ZC_GPIO_SPEED_MEDIUM */
    NRF_GPIO_PIN_S0S1,          /**< ZC_GPIO_SPEED_HIGH   */
    NRF_GPIO_PIN_S0S1,          /**< ZC_GPIO_SPEED_VHIGH  */
};

/*======================== 接口实现 ================================*/

/**
 * @brief   初始化 GPIO 引脚
 *
 * @param   pin    引脚编号（ZC_PA0 ~ ZC_PH15）
 * @param   mode   工作模式
 * @param   pull   上下拉配置
 * @param   speed  输出速度（Nordic 忽略此参数，使用标准驱动）
 * @return  0=成功，-1=参数无效
 */
int zc_gpio_init(uint32_t pin, zc_gpio_mode_t mode,
                 zc_gpio_pull_t pull, zc_gpio_speed_t speed)
{
    uint8_t abs_pin = pin_to_nrf_static(pin);

    if (abs_pin == 0xFF) {
        return -1;
    }

    /* 开漏输出：需要额外配置 */
    nrf_gpio_cfg(
        abs_pin,
        s_dir_map[mode],
        (mode == ZC_GPIO_MODE_INPUT || mode == ZC_GPIO_MODE_ANALOG)
            ? NRF_GPIO_PIN_INPUT_CONNECT
            : NRF_GPIO_PIN_INPUT_DISCONNECT,
        s_pull_map[pull],
        s_drive_map[speed],
        (mode == ZC_GPIO_MODE_OUT_OD || mode == ZC_GPIO_MODE_AF_OD)
            ? NRF_GPIO_PIN_NODRIVE
            : NRF_GPIO_PIN_HIGHDRIVEN);

    return 0;
}

/**
 * @brief   反初始化 GPIO 引脚（恢复默认输入状态）
 *
 * @param   pin  引脚编号
 * @return  0=成功，-1=失败
 */
int zc_gpio_deinit(uint32_t pin)
{
    uint8_t abs_pin = pin_to_nrf_static(pin);

    if (abs_pin == 0xFF) {
        return -1;
    }

    /* 恢复默认：输入、无上拉、断开输入 */
    nrf_gpio_cfg_default(abs_pin);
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
    uint8_t abs_pin = pin_to_nrf_static(pin);

    if (abs_pin == 0xFF) {
        return -1;
    }

    nrf_gpio_pin_write(abs_pin, level ? 1 : 0);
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
    uint8_t abs_pin = pin_to_nrf_static(pin);

    if (abs_pin == 0xFF) {
        return -1;
    }

    return (int)nrf_gpio_pin_read(abs_pin);
}

/**
 * @brief   翻转 GPIO 输出电平
 *
 * @param   pin  引脚编号
 * @return  0=成功，-1=失败
 */
int zc_gpio_toggle(uint32_t pin)
{
    uint8_t abs_pin = pin_to_nrf_static(pin);

    if (abs_pin == 0xFF) {
        return -1;
    }

    nrf_gpio_pin_toggle(abs_pin);
    return 0;
}

#endif /* BSP_USING_GPIO */
