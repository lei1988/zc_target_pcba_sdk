#include "board.h"
#include "zc_gpio_api.h"

/* RT-Thread 钩子：HAL_GetTick 对接 RT-Thread 系统时钟 */
uint32_t HAL_GetTick(void)
{
    extern uint32_t rt_tick_get(void);
    return rt_tick_get();
}

/* ------------------------------------------------------------------ */
static void system_clock_config(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    osc.OscillatorType      = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState            = RCC_HSE_ON;
    osc.PLL.PLLState        = RCC_PLL_ON;
    osc.PLL.PLLSource       = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLM            = 8;    /* HSE 8MHz / 8 = 1MHz VCO 输入 */
    osc.PLL.PLLN            = 360;  /* × 360 = 360MHz VCO 输出 */
    osc.PLL.PLLP            = 2;    /* / 2   = 180MHz SYSCLK */
    osc.PLL.PLLQ            = 7;    /* / 7   = ~51.4MHz USB/SDIO（近似，USB 需外部调整）*/
    HAL_RCC_OscConfig(&osc);

    HAL_PWREx_EnableOverDrive();    /* STM32F429 180MHz 需开启 Over-Drive */

    clk.ClockType      = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                         RCC_CLOCKTYPE_PCLK1  | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider  = RCC_SYSCLK_DIV1;     /* AHB  = 180MHz */
    clk.APB1CLKDivider = RCC_HCLK_DIV4;       /* APB1 =  45MHz */
    clk.APB2CLKDivider = RCC_HCLK_DIV2;       /* APB2 =  90MHz */
    HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5);
}

/* Port 索引 → GPIO_TypeDef*（与 drv_gpio.c 的 s_port_map 保持一致，覆盖 A~I 全部 Port）*/
static GPIO_TypeDef * const s_port_map[] = {
    GPIOA, GPIOB, GPIOC, GPIOD, GPIOE,
    GPIOF, GPIOG, GPIOH, GPIOI
};

/* ------------------------------------------------------------------ */
void board_motor_gpio_init(void)
{
    /* TIM1 PWM 引脚：UH/UL/VH/VL/WH/WL，每个引脚携带自己的 AF 编号，
     * 避免像旧实现那样在循环里错误复用单一 AF 常量 */
    static const struct { uint32_t pin; uint8_t af; } pwm_pins[] = {
        { BOARD_MOTOR_UH_PIN, BOARD_MOTOR_UH_AF },
        { BOARD_MOTOR_UL_PIN, BOARD_MOTOR_UL_AF },
        { BOARD_MOTOR_VH_PIN, BOARD_MOTOR_VH_AF },
        { BOARD_MOTOR_VL_PIN, BOARD_MOTOR_VL_AF },
        { BOARD_MOTOR_WH_PIN, BOARD_MOTOR_WH_AF },
        { BOARD_MOTOR_WL_PIN, BOARD_MOTOR_WL_AF },
    };
    for (int i = 0; i < 6; i++) {
        GPIO_InitTypeDef cfg = {0};
        cfg.Pin       = (uint16_t)(1u << ZC_PIN_NUM(pwm_pins[i].pin));
        cfg.Mode      = GPIO_MODE_AF_PP;
        cfg.Pull      = GPIO_NOPULL;
        cfg.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
        cfg.Alternate = pwm_pins[i].af;
        /* 使能对应 Port 时钟（此处简化，board_init 统一使能所有 Port）*/
        HAL_GPIO_Init(s_port_map[ZC_PIN_PORT(pwm_pins[i].pin)], &cfg);
    }

    /* 编码器引脚：TIM2_CH1/CH2 */
    GPIO_InitTypeDef enc = {0};
    enc.Mode      = GPIO_MODE_AF_PP;
    enc.Pull      = GPIO_PULLUP;
    enc.Speed     = GPIO_SPEED_FREQ_HIGH;
    enc.Alternate = BOARD_MOTOR_ENC_A_AF;
    enc.Pin       = (uint16_t)(1u << ZC_PIN_NUM(BOARD_MOTOR_ENC_A_PIN));
    HAL_GPIO_Init(GPIOA, &enc);
    enc.Pin       = (uint16_t)(1u << ZC_PIN_NUM(BOARD_MOTOR_ENC_B_PIN));
    HAL_GPIO_Init(GPIOA, &enc);

    /* 电机使能引脚（输出）*/
    zc_gpio_init(BOARD_MOTOR_EN_PIN, ZC_GPIO_MODE_OUT_PP, ZC_GPIO_PULL_NONE, ZC_GPIO_SPEED_LOW);
    zc_gpio_write(BOARD_MOTOR_EN_PIN, 0);  /* 默认关闭驱动器 */

    /* 故障引脚（外部中断输入）*/
    GPIO_InitTypeDef fault = {0};
    fault.Pin       = (uint16_t)(1u << ZC_PIN_NUM(BOARD_MOTOR_FAULT_PIN));
    fault.Mode      = GPIO_MODE_IT_FALLING;
    fault.Pull      = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOD, &fault);
    HAL_NVIC_SetPriority(BOARD_MOTOR_FAULT_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(BOARD_MOTOR_FAULT_IRQn);
}

/* ------------------------------------------------------------------ */
void board_flash_gpio_init(void)
{
    GPIO_InitTypeDef cfg = {0};
    cfg.Mode      = GPIO_MODE_AF_PP;
    cfg.Pull      = GPIO_NOPULL;
    cfg.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    cfg.Alternate = BOARD_FLASH_SPI_AF;

    __HAL_RCC_GPIOF_CLK_ENABLE();
    cfg.Pin = (uint16_t)((1u << ZC_PIN_NUM(BOARD_FLASH_SCK_PIN)) |
                          (1u << ZC_PIN_NUM(BOARD_FLASH_MISO_PIN)) |
                          (1u << ZC_PIN_NUM(BOARD_FLASH_MOSI_PIN)));
    HAL_GPIO_Init(GPIOF, &cfg);

    /* CS 软件控制，默认拉高（不选中）*/
    zc_gpio_init(BOARD_FLASH_CS_PIN, ZC_GPIO_MODE_OUT_PP, ZC_GPIO_PULL_NONE, ZC_GPIO_SPEED_HIGH);
    zc_gpio_write(BOARD_FLASH_CS_PIN, 1);
}

/* ------------------------------------------------------------------ */
void board_led_gpio_init(void)
{
    GPIO_InitTypeDef cfg = {0};
    cfg.Mode      = GPIO_MODE_AF_PP;
    cfg.Pull      = GPIO_NOPULL;
    cfg.Speed     = GPIO_SPEED_FREQ_LOW;
    cfg.Alternate = BOARD_LED_AF;

    __HAL_RCC_GPIOB_CLK_ENABLE();
    cfg.Pin = (uint16_t)((1u << ZC_PIN_NUM(BOARD_LED_R_PIN)) |
                          (1u << ZC_PIN_NUM(BOARD_LED_G_PIN)));
    HAL_GPIO_Init(GPIOB, &cfg);
    cfg.Pin = (uint16_t)(1u << ZC_PIN_NUM(BOARD_LED_B_PIN));
    HAL_GPIO_Init(GPIOB, &cfg);
}

/* ------------------------------------------------------------------ */
void board_light_gpio_init(void)
{
    GPIO_InitTypeDef cfg = {0};
    cfg.Mode      = GPIO_MODE_AF_OD;
    cfg.Pull      = GPIO_PULLUP;
    cfg.Speed     = GPIO_SPEED_FREQ_HIGH;
    cfg.Alternate = BOARD_LIGHT_I2C_AF;

    __HAL_RCC_GPIOB_CLK_ENABLE();
    cfg.Pin = (uint16_t)((1u << ZC_PIN_NUM(BOARD_LIGHT_SCL_PIN)) |
                          (1u << ZC_PIN_NUM(BOARD_LIGHT_SDA_PIN)));
    HAL_GPIO_Init(GPIOB, &cfg);
}

/* ------------------------------------------------------------------ */
void board_usb_gpio_init(void)
{
    GPIO_InitTypeDef cfg = {0};
    cfg.Mode      = GPIO_MODE_AF_PP;
    cfg.Pull      = GPIO_NOPULL;
    cfg.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    cfg.Alternate = BOARD_USB_AF;

    __HAL_RCC_GPIOA_CLK_ENABLE();
    cfg.Pin = (uint16_t)((1u << ZC_PIN_NUM(BOARD_USB_DM_PIN)) |
                          (1u << ZC_PIN_NUM(BOARD_USB_DP_PIN)));
    HAL_GPIO_Init(GPIOA, &cfg);
}

/* ------------------------------------------------------------------ */
void board_init(void)
{
    /* 使能所有 GPIO Port 时钟（统一处理，避免各子函数遗漏）*/
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_GPIOF_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE();

    system_clock_config();

    /* HAL 心跳（RT-Thread 环境下由 SysTick 提供）*/
    HAL_InitTick(TICK_INT_PRIORITY);

    board_motor_gpio_init();
    board_flash_gpio_init();
    board_led_gpio_init();
    board_light_gpio_init();
    board_usb_gpio_init();
    /* LTDC GPIO 由 drv_lcd.c 初始化（引脚较多，由驱动层统一管理）*/
}
