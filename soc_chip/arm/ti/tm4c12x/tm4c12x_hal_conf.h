#ifndef __TM4C12X_HAL_CONF_H
#define __TM4C12X_HAL_CONF_H

/* ======== 选择需要的 TivaWare 模块 ======== */
#define HAL_MODULE_ENABLED
#define HAL_GPIO_MODULE_ENABLED
#define HAL_UART_MODULE_ENABLED
#define HAL_SSI_MODULE_ENABLED
#define HAL_I2C_MODULE_ENABLED
#define HAL_ADC_MODULE_ENABLED
#define HAL_PWM_MODULE_ENABLED
#define HAL_CAN_MODULE_ENABLED
#define HAL_TIMER_MODULE_ENABLED
#define HAL_WATCHDOG_MODULE_ENABLED
#define HAL_USB_MODULE_ENABLED

/* ======== 系统时钟参数（根据板级实际值修改）======== */
#if !defined(SYS_CLOCK_HZ)
  #define SYS_CLOCK_HZ    80000000U   /* TM4C123x 主频 80 MHz */
#endif

#if !defined(SYS_CLOCK_HZ_TM4C129)
  #define SYS_CLOCK_HZ_TM4C129  120000000U   /* TM4C129x 主频 120 MHz */
#endif

/* ======== 外设时钟频率 ======== */
/* TM4C123x: 系统时钟 = 80 MHz, 外设时钟 = 系统时钟 */
/* TM4C129x: 系统时钟 = 120 MHz, 外设时钟 = 系统时钟 */

/* ======== 包含 TivaWare 头文件 ======== */
#include "hw_types.h"
#include "hw_memmap.h"
#include "hw_gpio.h"
#include "hw_uart.h"
#include "hw_ssi.h"
#include "hw_i2c.h"
#include "hw_adc.h"
#include "hw_pwm.h"
#include "hw_can.h"
#include "hw_timer.h"
#include "hw_usb.h"

#include "sysctl.h"
#include "interrupt.h"
#include "cpu.h"
#include "fpu.h"
#include "gpio.h"
#include "uart.h"
#include "ssi.h"
#include "i2c.h"
#include "adc.h"
#include "pwm.h"
#include "can.h"
#include "timer.h"
#include "watchdog.h"
#include "usb.h"
#include "pin_map.h"

/* ======== 断言（调试用，Release 版本置空）======== */
#ifdef USE_FULL_ASSERT
  #define assert_param(expr) ((expr) ? (void)0U : assert_failed((uint8_t *)__FILE__, __LINE__))
  void assert_failed(uint8_t *file, uint32_t line);
#else
  #define assert_param(expr) ((void)0U)
#endif

#endif /* __TM4C12X_HAL_CONF_H */
