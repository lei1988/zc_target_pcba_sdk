# Nuvoton M460 HAL Driver Files

## Overview

This directory contains the HAL (Hardware Abstraction Layer) driver files for the Nuvoton M460 series microcontrollers.

## Source

The HAL driver files are **NOT** included in this repository due to licensing restrictions.
You need to download them from the official Nuvoton website.

## How to Obtain

1. Visit the Nuvoton official website: https://www.nuvoton.com
2. Navigate to **Products** → **Microcontrollers** → **Arm Cortex-M4 MCUs** → **M460 Series**
3. Download the **M460 BSP (Board Support Package)** which includes:
   - HAL driver source files (`*.c`)
   - HAL driver header files (`*.h`)

## Required Files

The following files are expected in this directory:

### Inc/ (Header Files)
- `M460.h` - Main device header
- `clk.h` - Clock control driver header
- `gpio.h` - GPIO driver header
- `uart.h` - UART driver header
- `spi.h` - SPI driver header
- `i2c.h` - I2C driver header
- `adc.h` - ADC driver header
- `pwm.h` - PWM driver header
- `timer.h` - Timer driver header
- `sys.h` - System control driver header
- `can.h` - CAN driver header
- `dac.h` - DAC driver header
- `i2s.h` - I2S driver header
- `sdh.h` - SDH driver header
- `usbd.h` - USB Device driver header
- `usbh.h` - USB Host driver header
- `emac.h` - Ethernet MAC driver header
- `crc.h` - CRC driver header
- `trng.h` - TRNG driver header
- `ebi.h` - EBI driver header
- `qei.h` - QEI driver header
- `sc.h` - Smart Card driver header

### Src/ (Source Files)
- `sys.c` - System control driver
- `clk.c` - Clock control driver
- `timer.c` - Timer driver
- `uart.c` - UART driver
- `gpio.c` - GPIO driver
- `spi.c` - SPI driver
- `i2c.c` - I2C driver
- `adc.c` - ADC driver
- `pwm.c` - PWM driver
- `can.c` - CAN driver
- `dac.c` - DAC driver
- `i2s.c` - I2S driver
- `sdh.c` - SDH driver
- `usbd.c` - USB Device driver
- `usbh.c` - USB Host driver
- `emac.c` - Ethernet MAC driver
- `crc.c` - CRC driver
- `trng.c` - TRNG driver
- `ebi.c` - EBI driver
- `qei.c` - QEI driver
- `sc.c` - Smart Card driver

## Installation

After downloading the BSP package, copy the HAL driver files into the respective subdirectories:

```
hal/
├── Inc/   (all header files *.h)
└── Src/   (all source files *.c)
```

## Version Compatibility

Ensure that the HAL driver version matches the CMSIS files you are using.
It is recommended to use the latest stable BSP release from Nuvoton.
