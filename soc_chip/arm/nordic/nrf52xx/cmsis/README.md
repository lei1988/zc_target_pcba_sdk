# CMSIS 文件说明

本目录下的 CMSIS 文件需要从 Nordic 官方 nRF5 SDK 中获取。

## 文件来源

1. 从 Nordic 官网下载 nRF5 SDK：
   https://www.nordicsemi.com/Software-and-tools/Software/nRF5-SDK

2. 下载后，将以下文件复制到对应目录：

### Include/ 目录
从 `nRF5_SDK_xx/modules/nrfx/mdk/` 复制：
- nrf.h
- nrf52.h
- nrf52810.h (nRF52810)
- nrf52832.h (nRF52832)
- nrf52840.h (nRF52840)
- system_nrf52.h
- cmsis_nvic.h

### Source/Templates/gcc/ 目录
从 `nRF5_SDK_xx/modules/nrfx/mdk/gcc/` 复制：
- gcc_startup_nrf52.S

### Source/Templates/ 目录
从 `nRF5_SDK_xx/modules/nrfx/mdk/` 复制：
- system_nrf52.c

## 注意事项

- 请根据实际使用的 nRF5 SDK 版本选择对应的文件
- 确保芯片型号头文件与 Kconfig 中选择的型号一致
- 建议使用 nRF5 SDK v17.1.0 或更高版本
