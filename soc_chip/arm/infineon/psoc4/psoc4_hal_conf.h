#ifndef __PSOC4_HAL_CONF_H
#define __PSOC4_HAL_CONF_H

/* ======== PSoC4 PDL 模块启用 ======== */
#define CY_GPIO_ENABLED
#define CY_SYSLIB_ENABLED
#define CY_SYSCLK_ENABLED
#define CY_SYSINT_ENABLED
#define CY_SYSPM_ENABLED
#define CY_SYSTICK_ENABLED

#ifdef BSP_USING_ADC
  #define CY_CSD_ENABLED   /* CapSense/SAR ADC shared block */
#endif
#ifdef BSP_USING_UART
  #define CY_SCB_UART_ENABLED
#endif
#ifdef BSP_USING_SPI
  #define CY_SCB_SPI_ENABLED
#endif
#ifdef BSP_USING_I2C
  #define CY_SCB_I2C_ENABLED
  #define CY_SCB_EZI2C_ENABLED
#endif
#ifdef BSP_USING_PWM
  #define CY_TCPWM_PWM_ENABLED
#endif
#ifdef BSP_USING_TIMER
  #define CY_TCPWM_COUNTER_ENABLED
#endif

/* ======== 系统时钟参数 ======== */
#if !defined(CY_CLK_IMO_FREQ)
  #define CY_CLK_IMO_FREQ      48000000U   /* 内部主振荡器 (IMO) 频率，默认 48 MHz */
#endif

#if !defined(CY_CLK_ILO_FREQ)
  #define CY_CLK_ILO_FREQ      40000U      /* 内部低速振荡器 (ILO) ~40 kHz */
#endif

#if !defined(CY_CLK_WCO_FREQ)
  #define CY_CLK_WCO_FREQ      32768U      /* 外部晶振 32.768 kHz */
#endif

/* ======== 包含各模块头文件 ======== */
#include "cy_pdl.h"
#include "cy_device.h"

#endif /* __PSOC4_HAL_CONF_H */
