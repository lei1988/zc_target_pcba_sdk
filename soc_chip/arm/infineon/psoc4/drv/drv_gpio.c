/**
 * @file    drv_gpio.c
 * @brief   GPIO 外设驱动（PSoC4）
 *
 * @author  zc_team
 * @date    2026-07-19
 * @version v1.0
 *
 * 使用 Infineon PSoC4 PDL API 实现 zc_gpio_api.h 接口。
 * PSoC4 支持 GPIO_PRT0 ~ GPIO_PRT5 共 6 个 Port，每 Port 8 个引脚。
 */

#include "cy_pdl.h"
#include "cy_device.h"
#include "zc_gpio_api.h"

#ifdef BSP_USING_GPIO

/*======================== 私有常量 ================================*/

/** @brief Port 数量：PSoC4 CY8C4125PVA-S412 支持 PRT0~PRT4 */
#define GPIO_PORT_MAX  5

/*======================== 私有变量 ================================*/

/** @brief Port 索引 → GPIO_PRT 基址映射表 */
static GPIO_PRT_Type * const s_port_map[] = {
    GPIO_PRT0, GPIO_PRT1, GPIO_PRT2, GPIO_PRT3, GPIO_PRT4,
};

/*==================== 枚举 → PSoC4 常量映射表 =======================*/

/** @brief GPIO 模式 → PSoC4 驱动模式常量 */
static const uint32_t s_mode_map[] = {
    CY_GPIO_DM_HIGHZ,            /**< ZC_GPIO_MODE_INPUT   */
    CY_GPIO_DM_STRONG,           /**< ZC_GPIO_MODE_OUT_PP  */
    CY_GPIO_DM_OD_DRIVESLOW,     /**< ZC_GPIO_MODE_OUT_OD  */
    CY_GPIO_DM_STRONG,           /**< ZC_GPIO_MODE_AF_PP   */
    CY_GPIO_DM_OD_DRIVESLOW,     /**< ZC_GPIO_MODE_AF_OD   */
    CY_GPIO_DM_ANALOG,           /**< ZC_GPIO_MODE_ANALOG  */
};

/** @brief 上下拉 → PSoC4 驱动模式（仅输入模式有效）*/
static const uint32_t s_pull_map[] = {
    CY_GPIO_DM_HIGHZ,            /**< ZC_GPIO_PULL_NONE */
    CY_GPIO_DM_PULLUP,           /**< ZC_GPIO_PULL_UP   */
    CY_GPIO_DM_PULLDOWN,         /**< ZC_GPIO_PULL_DOWN */
};

/*======================== 接口实现 ================================*/

/**
 * @brief   初始化 GPIO 引脚
 *
 * @param   pin    引脚编号（ZC_PA0 ~ ZC_PF7）
 * @param   mode   工作模式
 * @param   pull   上下拉配置
 * @param   speed  输出速度（PSoC4 忽略，固定 strong drive）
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

    (void)speed; /* PSoC4 GPIO 速度不可配置 */

    GPIO_PRT_Type *base = s_port_map[port];

    /* 输入模式：根据上下拉选择驱动模式 */
    if (mode == ZC_GPIO_MODE_INPUT) {
        Cy_GPIO_Pin_FastInit(base, num, s_pull_map[pull],
                             (uint32_t)(0UL), (en_hsiom_sel_t)(0UL));
    } else {
        Cy_GPIO_Pin_FastInit(base, num, s_mode_map[mode],
                             (uint32_t)(0UL), (en_hsiom_sel_t)(0UL));
    }

    return 0;
}

/**
 * @brief   反初始化 GPIO 引脚（恢复默认高阻输入）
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

    Cy_GPIO_Pin_FastInit(s_port_map[port], num, CY_GPIO_DM_HIGHZ,
                         (uint32_t)(0UL), (en_hsiom_sel_t)(0UL));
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

    Cy_GPIO_Write(s_port_map[port], num, (uint32_t)(level ? 1UL : 0UL));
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

    return (int)Cy_GPIO_Read(s_port_map[port], num);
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

    if (port >= GPIO_PORT_MAX) {
        return -1;
    }

    Cy_GPIO_Inv(s_port_map[port], num);
    return 0;
}

#endif /* BSP_USING_GPIO */
