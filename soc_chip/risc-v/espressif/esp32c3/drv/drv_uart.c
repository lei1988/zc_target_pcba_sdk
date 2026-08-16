#include "esp32c3_regs.h"
#include <stdint.h>

/* ESP32-C3 APB clock is 80MHz (vs ESP32's 40MHz) */
#define APB_CLK_FREQ 80000000

int zc_uart_init(uint32_t id, uint32_t baud) {
    if (id > 1) return -1;  /* C3 has 2 UARTs */
    uint32_t div = APB_CLK_FREQ / baud;
    REG_WRITE(UART_CLKDIV_ADDR(id), div);
    REG_WRITE(UART_FIFO_ADDR(id), 0);
    return 0;
}

int zc_uart_send(uint32_t id, const uint8_t *data, uint32_t len) {
    if (id > 1) return -1;
    for (uint32_t i = 0; i < len; i++) {
        while (REG_READ(UART_STATUS_ADDR(id)) & (1 << 24));
        REG_WRITE(UART_FIFO_ADDR(id), data[i]);
    }
    return len;
}

int zc_uart_recv_byte(uint32_t id, uint8_t *byte) {
    if (id > 1) return -1;
    if (REG_READ(UART_STATUS_ADDR(id)) & (1 << 25)) {
        *byte = REG_READ(UART_FIFO_ADDR(id)) & 0xFF;
        return 0;
    }
    return -1;
}
