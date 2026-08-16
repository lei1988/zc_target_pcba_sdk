#ifndef __M460_HAL_CONF_H
#define __M460_HAL_CONF_H

/* ======== 选择需要的 HAL 模块 ======== */
#define HAL_MODULE_ENABLED
#define HAL_GPIO_MODULE_ENABLED
#define HAL_UART_MODULE_ENABLED
#define HAL_SPI_MODULE_ENABLED
#define HAL_I2C_MODULE_ENABLED
#define HAL_ADC_MODULE_ENABLED
#define HAL_PWM_MODULE_ENABLED
#define HAL_CAN_MODULE_ENABLED
#define HAL_DAC_MODULE_ENABLED
#define HAL_I2S_MODULE_ENABLED
#define HAL_SDH_MODULE_ENABLED
#define HAL_USBD_MODULE_ENABLED
#define HAL_USBH_MODULE_ENABLED
#define HAL_EMAC_MODULE_ENABLED
#define HAL_CRC_MODULE_ENABLED
#define HAL_TRNG_MODULE_ENABLED
#define HAL_EBI_MODULE_ENABLED
#define HAL_QEI_MODULE_ENABLED
#define HAL_SC_MODULE_ENABLED

/* ======== 振荡器参数（根据板级实际值修改）======== */
#if !defined(HXT_VALUE)
  #define HXT_VALUE    12000000U   /* 外部高速晶振频率（Hz），M460 常见 12 MHz */
#endif

#if !defined(HXT_STARTUP_TIMEOUT)
  #define HXT_STARTUP_TIMEOUT  5000U   /* us */
#endif

#if !defined(LXT_VALUE)
  #define LXT_VALUE    32768U      /* 外部低速晶振 32.768 kHz */
#endif

#if !defined(LXT_STARTUP_TIMEOUT)
  #define LXT_STARTUP_TIMEOUT  500000U   /* us */
#endif

#if !defined(HIRC_VALUE)
  #define HIRC_VALUE    12000000U  /* 内部高速 RC，12 MHz */
#endif

#if !defined(LIRC_VALUE)
  #define LIRC_VALUE    10000U     /* 内部低速 RC ~10 kHz */
#endif

/* ======== 系统时钟参数 ======== */
#define PLL_CLOCK_FREQ    192000000UL  /* PLL 输出频率，M460 最高 192 MHz */
#define SYSTEM_CLOCK_FREQ 192000000UL  /* 系统时钟频率 */

/* ======== SysTick 时钟源 ======== */
#define TICK_INT_PRIORITY   0x0FU

/* ======== 包含各模块头文件 ======== */
#include "M460.h"
#include "clk.h"
#include "gpio.h"
#include "uart.h"
#include "spi.h"
#include "i2c.h"
#include "adc.h"
#include "pwm.h"
#include "timer.h"
#include "sys.h"

#ifdef HAL_CAN_MODULE_ENABLED
  #include "can.h"
#endif
#ifdef HAL_DAC_MODULE_ENABLED
  #include "dac.h"
#endif
#ifdef HAL_I2S_MODULE_ENABLED
  #include "i2s.h"
#endif
#ifdef HAL_SDH_MODULE_ENABLED
  #include "sdh.h"
#endif
#ifdef HAL_USBD_MODULE_ENABLED
  #include "usbd.h"
#endif
#ifdef HAL_USBH_MODULE_ENABLED
  #include "usbh.h"
#endif
#ifdef HAL_EMAC_MODULE_ENABLED
  #include "emac.h"
#endif
#ifdef HAL_CRC_MODULE_ENABLED
  #include "crc.h"
#endif
#ifdef HAL_TRNG_MODULE_ENABLED
  #include "trng.h"
#endif
#ifdef HAL_EBI_MODULE_ENABLED
  #include "ebi.h"
#endif
#ifdef HAL_QEI_MODULE_ENABLED
  #include "qei.h"
#endif
#ifdef HAL_SC_MODULE_ENABLED
  #include "sc.h"
#endif

/* ======== 断言（调试用，Release 版本置空）======== */
#ifdef USE_FULL_ASSERT
  #define assert_param(expr) ((expr) ? (void)0U : assert_failed((uint8_t *)__FILE__, __LINE__))
  void assert_failed(uint8_t *file, uint32_t line);
#else
  #define assert_param(expr) ((void)0U)
#endif

#endif /* __M460_HAL_CONF_H */
