/**
 * @file    board.c
 * @brief   隆丰电子 STM32F429 PCBA 板级初始化实现
 *
 * 本文件结构复用仓库既有参考案例（stm32f429_customer_a/board.c）：
 * 时钟树配置 + 各外设 GPIO 初始化。本项目当前只落地电机（FOC）与
 * 光照传感器（BH1750）两个测试模块对应的 GPIO，LCD/SPI Flash/RGB LED/USB
 * 待客户确认引脚表后按同一模式补充（结构已在本文件预留位置注释标注）。
 */
#include "board.h"
#include "zc_gpio_api.h"

/** @brief RT-Thread 钩子：HAL_GetTick 对接 RT-Thread 系统时钟 */
uint32_t HAL_GetTick(void)
{
    extern uint32_t rt_tick_get(void);
    return rt_tick_get();
}

/** @brief Port 索引 -> GPIO_TypeDef*（与 drv_gpio.c 的 s_port_map 保持一致）*/
static GPIO_TypeDef * const s_port_map[] = {
    GPIOA, GPIOB, GPIOC, GPIOD, GPIOE,
    GPIOF, GPIOG, GPIOH, GPIOI
};

/**
 * @brief 系统时钟配置：HSE 8MHz -> PLL -> SYSCLK 180MHz
 */
static void system_clock_config(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState        = RCC_HSE_ON;
    osc.PLL.PLLState    = RCC_PLL_ON;
    osc.PLL.PLLSource   = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLM        = 8;
    osc.PLL.PLLN        = 360;
    osc.PLL.PLLP        = 2;
    osc.PLL.PLLQ        = 7;
    HAL_RCC_OscConfig(&osc);

    HAL_PWREx_EnableOverDrive();

    clk.ClockType      = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                         RCC_CLOCKTYPE_PCLK1  | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV4;
    clk.APB2CLKDivider = RCC_HCLK_DIV2;
    HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5);
}

/**
 * @brief 电机相关 GPIO 初始化（使能/故障引脚；PWM/ADC 引脚复用由
 *        zc_pwm_api.h / zc_adc_api.h 对应 drv 层在 init 时一并配置，
 *        本层只负责 zc_bl_motor_comp 直接调用 zc_gpio_api.h 的引脚）
 */
static void board_motor_gpio_init(void)
{
    /* en_pin / fault_pin 由 zc_bl_motor_init() 内部调用 zc_gpio_init 完成配置，
     * 此处只需确保对应 Port 时钟已使能（board_init 统一处理）*/
    (void)s_port_map;
}

/**
 * @brief 光照传感器 I2C 总线 GPIO 初始化（复用推挽开漏，AF4）
 */
static void board_light_gpio_init(void)
{
    GPIO_InitTypeDef cfg = {0};
    cfg.Mode      = GPIO_MODE_AF_OD;
    cfg.Pull      = GPIO_PULLUP;
    cfg.Speed     = GPIO_SPEED_FREQ_HIGH;
    cfg.Alternate = GPIO_AF4_I2C1;

    __HAL_RCC_GPIOB_CLK_ENABLE();
    cfg.Pin = GPIO_PIN_6 | GPIO_PIN_7;   /* I2C1_SCL=PB6, I2C1_SDA=PB7，占位引脚 */
    HAL_GPIO_Init(GPIOB, &cfg);
}

void board_init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();

    system_clock_config();

    HAL_InitTick(TICK_INT_PRIORITY);

    board_motor_gpio_init();
    board_light_gpio_init();

    /* LTDC/SPI Flash/RGB LED/USB GPIO 初始化：待客户确认引脚表后按
     * stm32f429_customer_a/board.c 的同一模式补充 */
}
