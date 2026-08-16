# TivaWare HAL Driver Files for TM4C12x

## Overview

This directory contains the HAL (Hardware Abstraction Layer) driver library files
for Texas Instruments Tiva C Series (TM4C12x) microcontrollers.

## Source

These files are part of the **TivaWare** SDK provided by Texas Instruments.
The official TivaWare SDK can be downloaded from TI's website:

- **TivaWare for C Series**: https://www.ti.com/tool/SW-TM4C
- **TivaWare GitHub Mirror**: https://github.com/utzig/tivaware

## Required Files

The following TivaWare driverlib source files need to be placed in this directory:

### Inc/ (Driver Library Headers)
- `hw_types.h` - Hardware type definitions
- `hw_memmap.h` - Memory map definitions
- `hw_gpio.h` - GPIO register definitions
- `hw_uart.h` - UART register definitions
- `hw_ssi.h` - SSI (SPI) register definitions
- `hw_i2c.h` - I2C register definitions
- `hw_adc.h` - ADC register definitions
- `hw_pwm.h` - PWM register definitions
- `hw_can.h` - CAN register definitions
- `hw_timer.h` - Timer register definitions
- `hw_usb.h` - USB register definitions
- `hw_nvic.h` - NVIC register definitions
- `hw_flash.h` - Flash register definitions
- `hw_sysctl.h` - System control register definitions
- `sysctl.h` - System control API header
- `gpio.h` - GPIO API header
- `uart.h` - UART API header
- `ssi.h` - SSI (SPI) API header
- `i2c.h` - I2C API header
- `adc.h` - ADC API header
- `pwm.h` - PWM API header
- `can.h` - CAN API header
- `timer.h` - Timer API header
- `watchdog.h` - Watchdog API header
- `interrupt.h` - Interrupt API header
- `cpu.h` - CPU API header
- `fpu.h` - FPU API header
- `usb.h` - USB API header
- `pin_map.h` - Pin mapping definitions

### Src/ (Driver Library Sources)
- `sysctl.c` - System control driver
- `gpio.c` - GPIO driver
- `uart.c` - UART driver
- `ssi.c` - SSI (SPI) driver
- `i2c.c` - I2C driver
- `adc.c` - ADC driver
- `pwm.c` - PWM driver
- `can.c` - CAN driver
- `timer.c` - Timer driver
- `watchdog.c` - Watchdog driver
- `interrupt.c` - Interrupt controller driver
- `cpu.c` - CPU driver
- `fpu.c` - FPU driver
- `usb.c` - USB driver

## Installation

1. Download the TivaWare SDK from TI's official website
2. Extract the package
3. Copy header files from `tivaware/inc/` to the `Inc/` directory
4. Copy source files from `tivaware/driverlib/` to the `Src/` directory

## Compatibility

The TivaWare driverlib is designed specifically for TM4C123x and TM4C129x
series devices. Ensure you are using a compatible version of the SDK.
