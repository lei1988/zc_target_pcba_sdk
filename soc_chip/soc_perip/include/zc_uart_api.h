#ifndef __ZC_UART_API_H
#define __ZC_UART_API_H

#include <stdint.h>

typedef enum {
    ZC_UART_STOPBITS_1   = 0,
    ZC_UART_STOPBITS_0_5 = 1,
    ZC_UART_STOPBITS_2   = 2,
    ZC_UART_STOPBITS_1_5 = 3,
} zc_uart_stopbits_t;

typedef enum {
    ZC_UART_PARITY_NONE = 0,
    ZC_UART_PARITY_EVEN = 1,
    ZC_UART_PARITY_ODD  = 2,
} zc_uart_parity_t;

typedef enum {
    ZC_UART_DATABITS_8 = 0,
    ZC_UART_DATABITS_9 = 1,
} zc_uart_databits_t;

typedef struct {
    uint8_t            id;        /* UART 实例编号，从 1 开始（USART1=1, USART2=2...）*/
    uint32_t           baudrate;
    zc_uart_databits_t databits;
    zc_uart_stopbits_t stopbits;
    zc_uart_parity_t   parity;
} zc_uart_cfg_t;

/* 由各芯片 drv/drv_uart.c 实现 */
int zc_uart_init(const zc_uart_cfg_t *cfg);
int zc_uart_deinit(uint8_t id);
int zc_uart_send(uint8_t id, const uint8_t *buf, uint16_t len, uint32_t timeout_ms);
int zc_uart_recv(uint8_t id, uint8_t *buf, uint16_t len, uint32_t timeout_ms);
int zc_uart_recv_byte(uint8_t id, uint8_t *byte, uint32_t timeout_ms);

#endif /* __ZC_UART_API_H */
