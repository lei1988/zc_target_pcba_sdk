#ifndef COMPILER_ABSTRACTION_H
#define COMPILER_ABSTRACTION_H
#include <stdint.h>
#include <stdbool.h>
#define __INLINE inline
#define __STATIC_INLINE static inline
#define NRF_STATIC_INLINE static inline
#define NRF_SECTION_VAR(x)
#define __ALIGN(n) __attribute__((aligned(n)))
#endif
