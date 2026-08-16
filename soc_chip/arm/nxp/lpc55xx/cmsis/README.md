# CMSIS for NXP LPC55xx

This directory contains the CMSIS (Cortex Microcontroller Software Interface Standard)
files for the NXP LPC55xx family of microcontrollers.

## Required Files

The following CMSIS files need to be downloaded from the NXP official SDK:

### Include/ directory:
- `LPC55xx.h` - Main CMSIS header for LPC55xx family
- `system_LPC55xx.h` - System configuration header

### Source/Templates/ directory:
- `system_LPC55xx.c` - System initialization source

### Source/Templates/gcc/ directory:
- `startup_LPC55xx.S` - GCC startup file

## How to Obtain

1. Download the NXP SDK package for LPC55xx from:
   https://mcuxpresso.nxp.com/

2. Extract the CMSIS files from the SDK package:
   - From `devices/LPC55xx/CMSIS/` directory of the SDK

3. Copy the files to the corresponding directories above.

## Supported Variants

- LPC551x (LPC551x1, LPC551x2)
- LPC552x (LPC552x1, LPC552x2)
- LPC55S6x (LPC55S69, LPC55S66, LPC55S65, LPC55S64)
