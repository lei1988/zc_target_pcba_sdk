#include "zc_gpio_api.h"
#include "tm4c12x_hal_conf.h"

#ifdef BSP_USING_GPIO

/* TM4C12x GPIO 端口基址映射表 */
static uint32_t const s_port_map[] = {
    GPIO_PORTA_BASE,
    GPIO_PORTB_BASE,
    GPIO_PORTC_BASE,
    GPIO_PORTD_BASE,
    GPIO_PORTE_BASE,
    GPIO_PORTF_BASE,
    GPIO_PORTG_BASE,
    GPIO_PORTH_BASE,
    GPIO_PORTJ_BASE,
};

/* 使能对应 Port 时钟 */
static void gpio_clk_enable(uint32_t port)
{
    switch (port) {
    case 0: SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA); break;
    case 1: SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB); break;
    case 2: SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOC); break;
    case 3: SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOD); break;
    case 4: SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOE); break;
    case 5: SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF); break;
    case 6: SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOG); break;
    case 7: SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOH); break;
    case 8: SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOJ); break;
    default: break;
    }
    /* 等待外设就绪 */
    SysCtlPeripheralReady(s_port_map[port]);
}

int zc_gpio_init(uint32_t pin, zc_gpio_mode_t mode, zc_gpio_pull_t pull, zc_gpio_speed_t speed)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);
    uint32_t pin_mask = (uint32_t)(1u << num);

    if (port >= sizeof(s_port_map) / sizeof(s_port_map[0])) return -1;

    gpio_clk_enable(port);

    /* 解锁 GPIO 锁（仅对 PD7、PF0 等需要解锁的引脚）*/
    HWREG(s_port_map[port] + GPIO_O_LOCK) = GPIO_LOCK_KEY;
    HWREG(s_port_map[port] + GPIO_O_CR)  |= pin_mask;

    /* 配置引脚方向 */
    switch (mode) {
    case ZC_GPIO_MODE_INPUT:
        GPIOPinTypeGPIOInput(s_port_map[port], pin_mask);
        break;
    case ZC_GPIO_MODE_OUT_PP:
    case ZC_GPIO_MODE_OUT_OD:
        GPIOPinTypeGPIOOutput(s_port_map[port], pin_mask);
        break;
    case ZC_GPIO_MODE_AF_PP:
    case ZC_GPIO_MODE_AF_OD:
        /* 复用功能需通过 GPIOPinConfigure 和 GPIOPinType 配置 */
        /* 此处仅设置为 GPIO 模式，复用功能由具体外设驱动配置 */
        GPIOPinTypeGPIOInput(s_port_map[port], pin_mask);
        break;
    case ZC_GPIO_MODE_ANALOG:
        /* 模拟模式：禁用数字功能 */
        GPIODirModeSet(s_port_map[port], pin_mask, GPIO_DIR_MODE_IN);
        GPIOPadConfigSet(s_port_map[port], pin_mask, GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_ANALOG);
        break;
    default:
        return -1;
    }

    /* 配置上下拉 */
    if (pull == ZC_GPIO_PULL_UP) {
        GPIOPadConfigSet(s_port_map[port], pin_mask, GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU);
    } else if (pull == ZC_GPIO_PULL_DOWN) {
        GPIOPadConfigSet(s_port_map[port], pin_mask, GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPD);
    } else {
        GPIOPadConfigSet(s_port_map[port], pin_mask, GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD);
    }

    return 0;
}

int zc_gpio_deinit(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);
    uint32_t pin_mask = (uint32_t)(1u << num);

    if (port >= sizeof(s_port_map) / sizeof(s_port_map[0])) return -1;

    /* 恢复为默认输入状态 */
    GPIOPinTypeGPIOInput(s_port_map[port], pin_mask);
    return 0;
}

int zc_gpio_write(uint32_t pin, uint8_t level)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);
    uint32_t pin_mask = (uint32_t)(1u << num);

    if (port >= sizeof(s_port_map) / sizeof(s_port_map[0])) return -1;

    GPIOPinWrite(s_port_map[port], pin_mask, level ? pin_mask : 0);
    return 0;
}

int zc_gpio_read(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);
    uint32_t pin_mask = (uint32_t)(1u << num);

    if (port >= sizeof(s_port_map) / sizeof(s_port_map[0])) return -1;

    return (GPIOPinRead(s_port_map[port], pin_mask) != 0) ? 1 : 0;
}

int zc_gpio_toggle(uint32_t pin)
{
    uint32_t port = ZC_PIN_PORT(pin);
    uint32_t num  = ZC_PIN_NUM(pin);
    uint32_t pin_mask = (uint32_t)(1u << num);

    if (port >= sizeof(s_port_map) / sizeof(s_port_map[0])) return -1;

    uint32_t val = GPIOPinRead(s_port_map[port], pin_mask);
    GPIOPinWrite(s_port_map[port], pin_mask, val ? 0 : pin_mask);
    return 0;
}

#endif /* BSP_USING_GPIO */
