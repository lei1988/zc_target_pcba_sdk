#ifndef NRFX_GLUE_H
#define NRFX_GLUE_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NRFX_ASSERT(expression)
#define NRFX_STATIC_ASSERT(expression)

#define NRFX_IRQ_PRIORITY 6
#define NRFX_IRQ_PRIORITY_SET(irq_number, priority) NVIC_SetPriority((IRQn_Type)(irq_number), (priority))
#define NRFX_IRQ_ENABLE(irq_number)               NVIC_EnableIRQ((IRQn_Type)(irq_number))
#define NRFX_IRQ_IS_ENABLED(irq_number)           NVIC_GetEnableIRQ((IRQn_Type)(irq_number))
#define NRFX_IRQ_DISABLE(irq_number)              NVIC_DisableIRQ((IRQn_Type)(irq_number))
#define NRFX_IRQ_PENDING_SET(irq_number)          NVIC_SetPendingIRQ((IRQn_Type)(irq_number))
#define NRFX_IRQ_PENDING_CLEAR(irq_number)        NVIC_ClearPendingIRQ((IRQn_Type)(irq_number))
#define NRFX_IRQ_IS_PENDING(irq_number)           NVIC_GetPendingIRQ((IRQn_Type)(irq_number))

#define NRFX_CRITICAL_SECTION_ENTER()       __disable_irq()
#define NRFX_CRITICAL_SECTION_EXIT()        __enable_irq()

#define NRFX_COREDEP_DELAY_DWT_BASED 0
#define NRFX_DELAY_US(us_time) do { volatile uint32_t _c=(us_time); while(_c--) { __NOP(); } } while(0)

#define nrfx_atomic_t uint32_t
#define NRFX_ATOMIC_FETCH_STORE(p_data, value) __sync_lock_test_and_set((p_data),(value))
#define NRFX_ATOMIC_FETCH_OR(p_data, value)    __sync_fetch_and_or((p_data),(value))
#define NRFX_ATOMIC_FETCH_AND(p_data, value)   __sync_fetch_and_and((p_data),(value))
#define NRFX_ATOMIC_FETCH_XOR(p_data, value)   __sync_fetch_and_xor((p_data),(value))
#define NRFX_ATOMIC_FETCH_ADD(p_data, value)   __sync_fetch_and_add((p_data),(value))
#define NRFX_ATOMIC_FETCH_SUB(p_data, value)   __sync_fetch_and_sub((p_data),(value))
#define NRFX_ATOMIC_CAS(p_data, old_value, new_value) __sync_val_compare_and_swap((p_data),(old_value),(new_value))

#define NRFX_CLZ(value) __builtin_clz((value))
#define NRFX_CTZ(value) __builtin_ctz((value))

#define NRFX_EVENT_READBACK_ENABLED 1

#define NRFY_CACHE_WB(p_buffer, size)
#define NRFY_CACHE_INV(p_buffer, size)
#define NRFY_CACHE_WBINV(p_buffer, size)

#define NRFX_DPPI_CHANNELS_USED   0
#define NRFX_DPPI_GROUPS_USED     0
#define NRFX_PPI_CHANNELS_USED    0
#define NRFX_PPI_GROUPS_USED      0
#define NRFX_GPIOTE_CHANNELS_USED 0
#define NRFX_EGUS_USED            0
#define NRFX_TIMERS_USED          0

#ifdef __cplusplus
}
#endif
#endif
