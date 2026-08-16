#ifndef __LPC55XX_HAL_CONF_H
#define __LPC55XX_HAL_CONF_H

/* ======== 选择需要的 HAL 模块 ======== */
#define HAL_MODULE_ENABLED
#define HAL_GPIO_MODULE_ENABLED
#define HAL_UART_MODULE_ENABLED
#define HAL_SPI_MODULE_ENABLED
#define HAL_I2C_MODULE_ENABLED
#define HAL_ADC_MODULE_ENABLED
#define HAL_PWM_MODULE_ENABLED
#define HAL_DMA_MODULE_ENABLED
#define HAL_FLASH_MODULE_ENABLED
#define HAL_POWER_MODULE_ENABLED
#define HAL_CLOCK_MODULE_ENABLED
#define HAL_RESET_MODULE_ENABLED
#define HAL_I2S_MODULE_ENABLED
#define HAL_DAC_MODULE_ENABLED
#define HAL_CAN_MODULE_ENABLED
#define HAL_USB_MODULE_ENABLED

/* ======== 振荡器参数（根据板级实际值修改）======== */
#if !defined(CLOCK_EXT_HZ)
  #define CLOCK_EXT_HZ    12000000U   /* 外部晶振频率（Hz），常见 12 MHz */
#endif

#if !defined(CLOCK_EXT_STARTUP_TIMEOUT)
  #define CLOCK_EXT_STARTUP_TIMEOUT  5000U   /* us */
#endif

#if !defined(CLOCK_FRO_12MHZ)
  #define CLOCK_FRO_12MHZ    12000000U   /* FRO 12 MHz */
#endif

#if !defined(CLOCK_FRO_48MHZ)
  #define CLOCK_FRO_48MHZ    48000000U   /* FRO 48 MHz */
#endif

#if !defined(CLOCK_FRO_96MHZ)
  #define CLOCK_FRO_96MHZ    96000000U   /* FRO 96 MHz */
#endif

/* ======== SysTick 优先级 ======== */
#define TICK_INT_PRIORITY   0x0FU

/* ======== 包含各模块头文件 ======== */
#include "fsl_common.h"
#include "fsl_clock.h"
#include "fsl_power.h"
#include "fsl_reset.h"
#include "fsl_gpio.h"

#ifdef HAL_UART_MODULE_ENABLED
  #include "fsl_usart.h"
#endif
#ifdef HAL_SPI_MODULE_ENABLED
  #include "fsl_spi.h"
#endif
#ifdef HAL_I2C_MODULE_ENABLED
  #include "fsl_i2c.h"
#endif
#ifdef HAL_ADC_MODULE_ENABLED
  #include "fsl_adc.h"
#endif
#ifdef HAL_PWM_MODULE_ENABLED
  #include "fsl_ctimer.h"
#endif
#ifdef HAL_I2S_MODULE_ENABLED
  #include "fsl_i2s.h"
#endif
#ifdef HAL_DAC_MODULE_ENABLED
  #include "fsl_dac.h"
#endif
#ifdef HAL_CAN_MODULE_ENABLED
  #include "fsl_can.h"
#endif
#ifdef HAL_USB_MODULE_ENABLED
  #include "fsl_usb.h"
#endif

/* ======== 断言（调试用，Release 版本置空）======== */
#ifdef USE_FULL_ASSERT
  #define assert_param(expr) ((expr) ? (void)0U : assert_failed((uint8_t *)__FILE__, __LINE__))
  void assert_failed(uint8_t *file, uint32_t line);
#else
  #define assert_param(expr) ((void)0U)
#endif

#endif /* __LPC55XX_HAL_CONF_H */
