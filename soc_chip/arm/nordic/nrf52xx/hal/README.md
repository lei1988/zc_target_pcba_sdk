# HAL 库文件说明

本目录下的 HAL 库文件需要从 Nordic 官方 nRF5 SDK 中获取。

## 文件来源

1. 从 Nordic 官网下载 nRF5 SDK：
   https://www.nordicsemi.com/Software-and-tools/Software/nRF5-SDK

2. 下载后，将以下文件复制到对应目录：

### Inc/ 目录
从 `nRF5_SDK_xx/modules/nrfx/hal/` 复制：
- nrf_gpio.h
- nrf_uarte.h
- nrf_spi.h
- nrf_twi.h
- nrf_saadc.h
- nrf_pwm.h

从 `nRF5_SDK_xx/modules/nrfx/drivers/include/` 复制（可选，驱动层使用）：
- nrfx_uarte.h
- nrfx_spi.h
- nrfx_twi.h
- nrfx_saadc.h
- nrfx_pwm.h
- nrfx_gpiote.h

### Src/ 目录
从 `nRF5_SDK_xx/modules/nrfx/drivers/src/` 复制（可选，驱动层使用）：
- nrf_drv_common.c
- nrf_drv_uarte.c
- nrf_drv_spi.c
- nrf_drv_spis.c
- nrf_drv_twi.c
- nrf_drv_twis.c
- nrf_drv_saadc.c
- nrf_drv_pwm.c
- nrf_drv_gpiote.c

## 注意事项

- 本驱动使用 Nordic nRF5 SDK 的 HAL 层 API（nrf_xxx.h），而非 nrfx 驱动层
- HAL 层 API 提供寄存器级别的直接操作，无需初始化复杂的驱动实例
- 请根据实际使用的 nRF5 SDK 版本选择对应的文件
- 建议使用 nRF5 SDK v17.1.0 或更高版本
