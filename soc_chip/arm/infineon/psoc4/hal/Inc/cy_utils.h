/**
 * @file    cy_utils.h
 * @brief   最小补齐：PDL system 库工具（CY_NOINIT、CyDelayCycles）
 */
#ifndef CY_UTILS_H
#define CY_UTILS_H

#include <stdint.h>

#define CY_NOINIT __attribute__((section(".noinit")))
#define CY_ALIGN(x) __attribute__((aligned(x)))
#define CY_WEAK __attribute__((weak))
#define CY_SECTION(name) __attribute__((section(name)))
#define CY_USED __attribute__((used))

static inline void CyDelayCycles(uint32_t cycles)
{
    while (cycles--) {
        __asm volatile("nop");
    }
}

/* ============ 寄存器操作宏（旧版 PDL 兼容，field 为字段名） ============ */

#define _BOOL2FLD(field, value) (((value) != false) ? (field ## _Msk) : 0UL)
#define _FLD2BOOL(field, value) (((value) & (field ## _Msk)) != 0UL)

#define _CLR_SET_FLD32U(reg, field, value) \
    (((reg) & ((uint32_t)(~(field ## _Msk)))) | (_VAL2FLD(field, value)))

#define CY_REG32_CLR_SET(reg, field, value) ((reg) = _CLR_SET_FLD32U((reg), field, (value)))

#define CY_REG32_SET(reg, field, value) \
    ((reg) = ((reg) | _VAL2FLD(field, value)))

#define CY_REG32_CLR(reg, field) \
    ((reg) = ((reg) & ~((uint32_t)(field ## _Msk))))

#define CY_REG32_READ(reg)     ((uint32_t)(reg))
#define CY_REG32_WRITE(reg, value)  ((reg) = (value))
#define CY_GET_REG32(reg)      ((uint32_t)(reg))
#define CY_SET_REG32(reg, value)    ((reg) = (value))

#define CY_SYSLIB_DIV_ROUND(a, b)   (((a) + ((b) / 2U)) / (b))
#define CY_SYSLIB_DIV_ROUNDUP(a, b) ((((a) - 1U) / (b)) + 1U)

#endif /* CY_UTILS_H */

