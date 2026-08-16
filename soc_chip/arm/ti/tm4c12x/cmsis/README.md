# TivaWare CMSIS Device Files for TM4C12x

## Overview

This directory contains the CMSIS (Cortex Microcontroller Software Interface Standard)
device files for Texas Instruments Tiva C Series (TM4C12x) microcontrollers.

## Source

These files are part of the **TivaWare** SDK provided by Texas Instruments.
The official TivaWare SDK can be downloaded from TI's website:

- **TivaWare for C Series**: https://www.ti.com/tool/SW-TM4C
- **TivaWare GitHub Mirror**: https://github.com/utzig/tivaware

## Required Files

The following CMSIS device files need to be placed in this directory:

### Include/ (CMSIS Device Headers)
- `TM4C123.h` - Device header for TM4C123x series
- `TM4C129.h` - Device header for TM4C129x series
- `TM4C129N.h` - Device header for TM4C129N series
- `TM4C129X.h` - Device header for TM4C129X series
- `system_TM4C123.h` - System header for TM4C123x series
- `system_TM4C129.h` - System header for TM4C129x series

### Source/Templates/ (Startup Code)
- `startup_gcc_TM4C123.S` - GCC startup file for TM4C123x
- `startup_gcc_TM4C129.S` - GCC startup file for TM4C129x

### Source/Templates/gcc/ (Linker Scripts)
- `TM4C123.ld` - Linker script for TM4C123x
- `TM4C129.ld` - Linker script for TM4C129x

## Installation

1. Download the TivaWare SDK from TI's official website
2. Extract the package
3. Copy the CMSIS files from `tivaware/inc/` to the `Include/` directory
4. Copy startup files from `tivaware/startup_gcc/` to `Source/Templates/gcc/`
5. Copy linker scripts from `tivaware/` to `Source/Templates/gcc/`

## Compatibility

Ensure that the CMSIS Core files are compatible with the CMSIS Device files.
The CMSIS Core files are located in `soc_chip/arm/cmsis_core/CMSIS/Core/Include/`.
