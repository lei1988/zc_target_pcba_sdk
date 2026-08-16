# HAL Library for NXP LPC55xx

This directory contains the HAL (Hardware Abstraction Layer) library files
for the NXP LPC55xx family of microcontrollers.

## Required Files

The following HAL library files need to be downloaded from the NXP official SDK:

### Inc/ directory (Header files):
- `fsl_common.h` - Common definitions
- `fsl_clock.h` - Clock control
- `fsl_power.h` - Power management
- `fsl_reset.h` - Reset control
- `fsl_gpio.h` - GPIO driver
- `fsl_iocon.h` - IOCON (pin mux/configuration)
- `fsl_usart.h` - USART driver
- `fsl_spi.h` - SPI driver
- `fsl_i2c.h` - I2C driver
- `fsl_adc.h` - ADC driver
- `fsl_ctimer.h` - CTimer (PWM) driver
- `fsl_inputmux.h` - Input multiplexer
- `fsl_pint.h` - Pin interrupt
- `fsl_dma.h` - DMA driver
- `fsl_i2s.h` - I2S driver
- `fsl_dac.h` - DAC driver
- `fsl_can.h` - CAN driver
- `fsl_usb.h` - USB driver

### Src/ directory (Source files):
- `fsl_clock.c` - Clock control implementation
- `fsl_power.c` - Power management implementation
- `fsl_reset.c` - Reset control implementation
- `fsl_common.c` - Common utilities
- `fsl_gpio.c` - GPIO driver implementation
- `fsl_usart.c` - USART driver implementation
- `fsl_spi.c` - SPI driver implementation
- `fsl_i2c.c` - I2C driver implementation
- `fsl_adc.c` - ADC driver implementation
- `fsl_ctimer.c` - CTimer driver implementation

## How to Obtain

1. Download the NXP SDK package for LPC55xx from:
   https://mcuxpresso.nxp.com/

2. Extract the HAL driver files from the SDK package:
   - From `devices/LPC55xx/drivers/` directory of the SDK

3. Copy the header files to `Inc/` and source files to `Src/`.

## Supported Variants

- LPC551x
- LPC552x
- LPC55S6x
