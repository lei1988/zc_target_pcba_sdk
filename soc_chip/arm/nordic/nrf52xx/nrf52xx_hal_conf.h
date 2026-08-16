#ifndef __NRF52XX_HAL_CONF_H
#define __NRF52XX_HAL_CONF_H

/* ======== 选择需要的 HAL 模块 ======== */
#define HAL_MODULE_ENABLED
#define HAL_GPIO_MODULE_ENABLED
#define HAL_UART_MODULE_ENABLED
#define HAL_SPI_MODULE_ENABLED
#define HAL_TWI_MODULE_ENABLED
#define HAL_SAADC_MODULE_ENABLED
#define HAL_PWM_MODULE_ENABLED

/* ======== 振荡器参数（根据板级实际值修改）======== */
#if !defined(HFCLK_XTAL_FREQ)
  #define HFCLK_XTAL_FREQ    64000000U   /* 内部高频 RC 振荡器 64 MHz */
#endif

#if !defined(LFCLK_XTAL_FREQ)
  #define LFCLK_XTAL_FREQ    32768U      /* 外部低速晶振 32.768 kHz */
#endif

/* ======== SysTick 时钟源 ======== */
#define TICK_INT_PRIORITY   0x0FU

/* ======== 包含各模块头文件 ======== */
#include "nrf.h"
#include "nrf_gpio.h"
#include "nrf_uarte.h"
#include "nrf_spi.h"
#include "nrf_twi.h"
#include "nrf_saadc.h"
#include "nrf_pwm.h"

/* ======== 断言（调试用，Release 版本置空）======== */
#ifdef USE_FULL_ASSERT
  #define assert_param(expr) ((expr) ? (void)0U : assert_failed((uint8_t *)__FILE__, __LINE__))
  void assert_failed(uint8_t *file, uint32_t line);
#else
  #define assert_param(expr) ((void)0U)
#endif

#endif /* __NRF52XX_HAL_CONF_H */
