# Nuvoton M460 CMSIS Device Files

## Overview

This directory contains the CMSIS device files for the Nuvoton M460 series microcontrollers.

## Source

The CMSIS files are **NOT** included in this repository due to licensing restrictions.
You need to download them from the official Nuvoton website.

## How to Obtain

1. Visit the Nuvoton official website: https://www.nuvoton.com
2. Navigate to **Products** → **Microcontrollers** → **Arm Cortex-M4 MCUs** → **M460 Series**
3. Download the **M460 BSP (Board Support Package)** which includes:
   - CMSIS device header files (`M460.h`, `system_M460.h`, etc.)
   - Startup files (`startup_M460.s`, `startup_M460.S`, etc.)
   - System source files (`system_M460.c`)

## Required Files

The following files are expected in this directory:

### Include/
- `M460.h` - Device header file with all peripheral register definitions
- `system_M460.h` - System configuration header

### Source/Templates/
- `system_M460.c` - System clock and initialization functions

### Source/Templates/gcc/
- `startup_M460.S` - GCC startup file for M460 series

## Installation

After downloading the BSP package, copy the CMSIS files into the respective subdirectories:

```
cmsis/
├── Include/
│   ├── M460.h
│   └── system_M460.h
└── Source/
    └── Templates/
        ├── system_M460.c
        └── gcc/
            └── startup_M460.S
```

## Version Compatibility

Ensure that the CMSIS files match the HAL driver version you are using.
It is recommended to use the latest stable BSP release from Nuvoton.
