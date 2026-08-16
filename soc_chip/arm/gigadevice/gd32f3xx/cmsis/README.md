# GD32F3xx CMSIS Device Component

## Overview

This directory contains the CMSIS device files for the GigaDevice GD32F3xx series.

## Required Files

The following CMSIS files need to be downloaded from the GigaDevice official SDK
(GD32F3xx_Firmware_Library):

### Include/ (CMSIS Device Headers)
- gd32f3xx.h
- system_gd32f3xx.h
- gd32f3xx_libopt.h

### Source/ (CMSIS Device Source)
- system_gd32f3xx.c

### Source/Templates/gcc/ (Startup Files)
- startup_gd32f3xx.s

## Download

Please download the GD32F3xx_Firmware_Library from GigaDevice official website:
https://www.gigadevice.com/

Or use the GigaDevice.GD32F3xx_DFP pack from Keil/ARM CMSIS-Pack.

## Directory Structure

```
cmsis/
├── Include/           # CMSIS device header files
├── Source/
│   ├── system_gd32f3xx.c
│   └── Templates/
│       └── gcc/
│           └── startup_gd32f3xx.s
└── README.md
```
