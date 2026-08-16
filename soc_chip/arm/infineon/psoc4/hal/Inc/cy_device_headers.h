/**
 * @file    cy_device_headers.h
 * @brief   PSoC4 设备头文件选择（补齐缺失项）
 *
 * 原 PDL 需要 PSoC Creator 生成本文件来根据具体设备宏选择设备头。
 * 此处按系列宏映射到代表性设备（PSoC4100 -> CY8C4125PVA-S412）。
 */
#ifndef CY_DEVICE_HEADERS_H
#define CY_DEVICE_HEADERS_H

#if defined(CY_PSOC4100)
#include "cy8c4125lqa_s433.h"
#elif defined(CY_PSOC4200)
#include "cy8c4247azi_m485.h"
#elif defined(CY_PSOC4500)
#include "cy8c4547azi_s465.h"
#else
#include "cy8c4125lqa_s433.h"
#endif

#endif /* CY_DEVICE_HEADERS_H */
