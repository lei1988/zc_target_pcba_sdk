/**
 * @file    board.c
 * @brief   空气炸锅 STM32F103 PCBA 板级初始化实现（BSP 适配）
 *
 * 本文件负责芯片相关的 BSP：系统时钟树配置 + 各外设 GPIO 时钟使能。
 * 加热/风扇的 PWM 引脚复用、ADC 引脚复用由 zc_pwm_api.h / zc_adc_api.h
 * 对应 drv 层在 init 时一并配置，本层只负责 mod_comp 组件直接调用
 * zc_gpio_api.h 的引脚（使能脚、蜂鸣器脚、按键脚）。
 */
#include "board.h"

/** @brief RT-Thread 钩子：HAL_GetTick 对接 RT-Thread 系统时钟 */
uint32_t HAL_GetTick(void)
{
    extern uint32_t rt_tick_get(void);
    return rt_tick_get();
}

/** @brief 系统时钟：HSE 8MHz -> PLL x9 -> SYSCLK 72MHz（STM32F103） */
static void system_clock_config(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    osc.OscillatorType      = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState            = RCC_HSE_ON;
    osc.HSEPredivValue      = RCC_HSE_PREDIV_DIV1;
    osc.PLL.PLLState        = RCC_PLL_ON;
    osc.PLL.PLLSource       = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLMUL          = RCC_PLL_MUL9;
    HAL_RCC_OscConfig(&osc);

    clk.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                         RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV2;
    clk.APB2CLKDivider = RCC_HCLK_DIV1;
    HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_2);
}

void board_init(void)
{
    /* 使能用到的 GPIO 端口时钟（使能脚/蜂鸣器/按键所在端口） */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    system_clock_config();
    HAL_InitTick(TICK_INT_PRIORITY);
}
