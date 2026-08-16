/**
 * @file    nrf.h
 * @brief   最小补齐：Nordic 主头（按设备宏选择设备头）
 */
#ifndef NRF_H
#define NRF_H

#if defined(NRF52832_XXAA)
#include "nrf52832.h"
#else
#include "nrf52.h"
#endif

#endif /* NRF_H */
