#ifndef __GD32F20X_HAL_CONF_H
#define __GD32F20X_HAL_CONF_H

/* ======== 选择需要的 HAL 模块 ======== */
#define HAL_MODULE_ENABLED
#define HAL_ADC_MODULE_ENABLED
#define HAL_CORTEX_MODULE_ENABLED
#define HAL_DMA_MODULE_ENABLED
#define HAL_FMC_MODULE_ENABLED
#define HAL_GPIO_MODULE_ENABLED
#define HAL_I2C_MODULE_ENABLED
#define HAL_PMU_MODULE_ENABLED
#define HAL_RCU_MODULE_ENABLED
#define HAL_SPI_MODULE_ENABLED
#define HAL_TIM_MODULE_ENABLED
#define HAL_USART_MODULE_ENABLED

/* ======== 振荡器参数 ======== */
#if !defined(HXTAL_VALUE)
  #define HXTAL_VALUE    8000000U
#endif
#if !defined(HXTAL_STARTUP_TIMEOUT)
  #define HXTAL_STARTUP_TIMEOUT  100U
#endif
#if !defined(IRC8M_VALUE)
  #define IRC8M_VALUE    8000000U
#endif
#if !defined(IRC40K_VALUE)
  #define IRC40K_VALUE    40000U
#endif
#if !defined(LXTAL_VALUE)
  #define LXTAL_VALUE    32768U
#endif
#if !defined(LXTAL_STARTUP_TIMEOUT)
  #define LXTAL_STARTUP_TIMEOUT  5000U
#endif

#define TICK_INT_PRIORITY   0x0FU

#include "gd32f20x_hal_rcu.h"
#include "gd32f20x_hal_gpio.h"
#include "gd32f20x_hal_dma.h"
#include "gd32f20x_hal_cortex.h"
#include "gd32f20x_hal_pmu.h"
#include "gd32f20x_hal_fmc.h"

#ifdef HAL_ADC_MODULE_ENABLED
  #include "gd32f20x_hal_adc.h"
#endif
#ifdef HAL_I2C_MODULE_ENABLED
  #include "gd32f20x_hal_i2c.h"
#endif
#ifdef HAL_SPI_MODULE_ENABLED
  #include "gd32f20x_hal_spi.h"
#endif
#ifdef HAL_TIM_MODULE_ENABLED
  #include "gd32f20x_hal_tim.h"
#endif
#ifdef HAL_USART_MODULE_ENABLED
  #include "gd32f20x_hal_usart.h"
#endif

#ifdef USE_FULL_ASSERT
  #define assert_param(expr) ((expr) ? (void)0U : assert_failed((uint8_t *)__FILE__, __LINE__))
  void assert_failed(uint8_t *file, uint32_t line);
#else
  #define assert_param(expr) ((void)0U)
#endif

#endif /* __GD32F20X_HAL_CONF_H */
