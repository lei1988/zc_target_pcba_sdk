#ifndef __GD32L23X_HAL_CONF_H
#define __GD32L23X_HAL_CONF_H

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

/* ======== 振荡器参数（根据板级实际值修改）======== */
#if !defined(HXTAL_VALUE)
  #define HXTAL_VALUE    8000000U    /* 外部高速晶振频率（Hz），常见 8/12/25 MHz */
#endif

#if !defined(HXTAL_STARTUP_TIMEOUT)
  #define HXTAL_STARTUP_TIMEOUT  100U   /* ms */
#endif

#if !defined(IRC16M_VALUE)
  #define IRC16M_VALUE   16000000U   /* 内部高速 RC，固定 16 MHz */
#endif

#if !defined(IRC48M_VALUE)
  #define IRC48M_VALUE   48000000U   /* 内部 48 MHz RC 振荡器 */
#endif

#if !defined(IRC32K_VALUE)
  #define IRC32K_VALUE    32000U     /* 内部低速 RC ~32 kHz */
#endif

#if !defined(LXTAL_VALUE)
  #define LXTAL_VALUE    32768U      /* 外部低速晶振 32.768 kHz */
#endif

#if !defined(LXTAL_STARTUP_TIMEOUT)
  #define LXTAL_STARTUP_TIMEOUT  5000U   /* ms */
#endif

/* ======== SysTick 时钟源 ======== */
#define TICK_INT_PRIORITY   0x0FU

/* ======== 包含各模块头文件 ======== */
#include "gd32l23x_hal_rcu.h"
#include "gd32l23x_hal_gpio.h"
#include "gd32l23x_hal_dma.h"
#include "gd32l23x_hal_cortex.h"
#include "gd32l23x_hal_pmu.h"
#include "gd32l23x_hal_fmc.h"

#ifdef HAL_ADC_MODULE_ENABLED
  #include "gd32l23x_hal_adc.h"
#endif
#ifdef HAL_I2C_MODULE_ENABLED
  #include "gd32l23x_hal_i2c.h"
#endif
#ifdef HAL_SPI_MODULE_ENABLED
  #include "gd32l23x_hal_spi.h"
#endif
#ifdef HAL_TIM_MODULE_ENABLED
  #include "gd32l23x_hal_tim.h"
#endif
#ifdef HAL_USART_MODULE_ENABLED
  #include "gd32l23x_hal_usart.h"
#endif

/* ======== 断言（调试用，Release 版本置空）======== */
#ifdef USE_FULL_ASSERT
  #define assert_param(expr) ((expr) ? (void)0U : assert_failed((uint8_t *)__FILE__, __LINE__))
  void assert_failed(uint8_t *file, uint32_t line);
#else
  #define assert_param(expr) ((void)0U)
#endif

#endif /* __GD32L23X_HAL_CONF_H */
