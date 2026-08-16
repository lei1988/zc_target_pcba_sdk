#ifndef CY_RESULT_H
#define CY_RESULT_H

#include <stdint.h>

typedef uint32_t cy_rslt_t;

#define CY_RSLT_TYPE_POSITION   (30u)
#define CY_RSLT_TYPE_MASK       (0x3u << 30u)
#define CY_RSLT_TYPE_INFO       (0x0u << 30u)
#define CY_RSLT_TYPE_WARNING    (0x1u << 30u)
#define CY_RSLT_TYPE_ERROR      (0x2u << 30u)
#define CY_RSLT_MODULE_POSITION (16u)
#define CY_RSLT_MODULE_MASK     (0xFFu << 16u)
#define CY_RSLT_CODE_MASK       (0xFFFFu)
#define CY_RSLT_SUCCESS         ((cy_rslt_t)0u)

#endif /* CY_RESULT_H */
