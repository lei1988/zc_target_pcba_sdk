#ifndef __STM32H7XX_HAL_CONF_H
#define __STM32H7XX_HAL_CONF_H

/* ======== 选择需要的 HAL 模块 ======== */
/* 注：H7 的 CAN 为 FDCAN；SDIO 外设名为 SDMMC（HAL 文件名仍为 hal_sd）*/
#define HAL_MODULE_ENABLED
#define HAL_ADC_MODULE_ENABLED
#define HAL_CORTEX_MODULE_ENABLED
#define HAL_DAC_MODULE_ENABLED
#define HAL_DMA_MODULE_ENABLED
#define HAL_EXTI_MODULE_ENABLED
#define HAL_FDCAN_MODULE_ENABLED
#define HAL_FLASH_MODULE_ENABLED
#define HAL_GPIO_MODULE_ENABLED
#define HAL_I2C_MODULE_ENABLED
#define HAL_I2S_MODULE_ENABLED
#define HAL_IWDG_MODULE_ENABLED
#define HAL_PWR_MODULE_ENABLED
#define HAL_RCC_MODULE_ENABLED
#define HAL_SD_MODULE_ENABLED
#define HAL_SPI_MODULE_ENABLED
#define HAL_TIM_MODULE_ENABLED
#define HAL_UART_MODULE_ENABLED
#define HAL_USART_MODULE_ENABLED
#define HAL_WWDG_MODULE_ENABLED
#define HAL_PCD_MODULE_ENABLED

/* ======== 振荡器参数（根据板级实际值修改）======== */
#if !defined(HSE_VALUE)
  #define HSE_VALUE    8000000U    /* 外部高速晶振频率（Hz），常见 8/25 MHz */
#endif

#if !defined(HSE_STARTUP_TIMEOUT)
  #define HSE_STARTUP_TIMEOUT  100U   /* ms */
#endif

#if !defined(HSI_VALUE)
  #define HSI_VALUE    64000000U   /* H7 内部高速 RC，固定 64 MHz */
#endif

#if !defined(CSI_VALUE)
  #define CSI_VALUE    4000000U    /* H7 内部低功耗 RC，固定 4 MHz */
#endif

#if !defined(HSI48_VALUE)
  #define HSI48_VALUE  48000000U   /* H7 内部 48 MHz RC（USB/RNG 用）*/
#endif

#if !defined(LSI_VALUE)
  #define LSI_VALUE    32000U      /* 内部低速 RC ~32 kHz */
#endif

#if !defined(LSE_VALUE)
  #define LSE_VALUE    32768U      /* 外部低速晶振 32.768 kHz */
#endif

#if !defined(LSE_STARTUP_TIMEOUT)
  #define LSE_STARTUP_TIMEOUT  5000U   /* ms */
#endif

#if !defined(EXTERNAL_CLOCK_VALUE)
  #define EXTERNAL_CLOCK_VALUE  12288000U   /* I2S 外部时钟（Hz）*/
#endif

/* ======== 系统配置 ======== */
#define VDD_VALUE               3300U   /* 电源电压（mV）*/
#define TICK_INT_PRIORITY       0x0FU   /* SysTick 中断优先级 */
#define USE_RTOS                0U
#define PREFETCH_ENABLE         1U
#define INSTRUCTION_CACHE_ENABLE 1U
#define DATA_CACHE_ENABLE       1U

/* ======== HAL 回调注册（全部关闭，使用静态回调）======== */
#define USE_HAL_ADC_REGISTER_CALLBACKS    0U
#define USE_HAL_DAC_REGISTER_CALLBACKS    0U
#define USE_HAL_FDCAN_REGISTER_CALLBACKS  0U
#define USE_HAL_I2C_REGISTER_CALLBACKS    0U
#define USE_HAL_I2S_REGISTER_CALLBACKS    0U
#define USE_HAL_PCD_REGISTER_CALLBACKS    0U
#define USE_HAL_SD_REGISTER_CALLBACKS     0U
#define USE_HAL_SPI_REGISTER_CALLBACKS    0U
#define USE_HAL_TIM_REGISTER_CALLBACKS    0U
#define USE_HAL_UART_REGISTER_CALLBACKS   0U
#define USE_HAL_USART_REGISTER_CALLBACKS  0U

/* ======== 包含各模块头文件 ======== */
#include "stm32h7xx_hal_rcc.h"
#include "stm32h7xx_hal_gpio.h"
#include "stm32h7xx_hal_dma.h"
#include "stm32h7xx_hal_cortex.h"
#include "stm32h7xx_hal_pwr.h"
#include "stm32h7xx_hal_flash.h"
#include "stm32h7xx_hal_exti.h"

#ifdef HAL_ADC_MODULE_ENABLED
  #include "stm32h7xx_hal_adc.h"
#endif
#ifdef HAL_FDCAN_MODULE_ENABLED
  #include "stm32h7xx_hal_fdcan.h"
#endif
#ifdef HAL_DAC_MODULE_ENABLED
  #include "stm32h7xx_hal_dac.h"
#endif
#ifdef HAL_I2C_MODULE_ENABLED
  #include "stm32h7xx_hal_i2c.h"
#endif
#ifdef HAL_I2S_MODULE_ENABLED
  #include "stm32h7xx_hal_i2s.h"
#endif
#ifdef HAL_IWDG_MODULE_ENABLED
  #include "stm32h7xx_hal_iwdg.h"
#endif
#ifdef HAL_SD_MODULE_ENABLED
  #include "stm32h7xx_hal_sd.h"
#endif
#ifdef HAL_SPI_MODULE_ENABLED
  #include "stm32h7xx_hal_spi.h"
#endif
#ifdef HAL_TIM_MODULE_ENABLED
  #include "stm32h7xx_hal_tim.h"
#endif
#ifdef HAL_UART_MODULE_ENABLED
  #include "stm32h7xx_hal_uart.h"
#endif
#ifdef HAL_USART_MODULE_ENABLED
  #include "stm32h7xx_hal_usart.h"
#endif
#ifdef HAL_WWDG_MODULE_ENABLED
  #include "stm32h7xx_hal_wwdg.h"
#endif
#ifdef HAL_PCD_MODULE_ENABLED
  #include "stm32h7xx_hal_pcd.h"
#endif

/* ======== 断言（调试用，Release 版本置空）======== */
#ifdef USE_FULL_ASSERT
  #define assert_param(expr) ((expr) ? (void)0U : assert_failed((uint8_t *)__FILE__, __LINE__))
  void assert_failed(uint8_t *file, uint32_t line);
#else
  #define assert_param(expr) ((void)0U)
#endif

#endif /* __STM32H7XX_HAL_CONF_H */
