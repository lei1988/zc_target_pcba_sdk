#include "zc_uart_api.h"
#include "fsl_usart.h"
#include "fsl_clock.h"
#include "fsl_reset.h"
#include <string.h>

#ifdef BSP_USING_UART

#define UART_INST_MAX  3

static USART_Type *s_uart_base[UART_INST_MAX];
static uint32_t     s_uart_clk[UART_INST_MAX];

static USART_Type * const s_inst_map[] = {
    USART0, USART1, USART2
};

static void uart_clk_enable(uint8_t id)
{
    switch (id) {
    case 1: CLOCK_EnableClock(kCLOCK_Uart0); break;
    case 2: CLOCK_EnableClock(kCLOCK_Uart1); break;
    case 3: CLOCK_EnableClock(kCLOCK_Uart2); break;
    default: break;
    }
}

static const usart_parity_mode_t s_parity_map[] = {
    kUSART_ParityDisabled,
    kUSART_ParityEven,
    kUSART_ParityOdd,
};

static const usart_stop_bit_count_t s_stopbits_map[] = {
    kUSART_OneStopBit,
    kUSART_HalfStopBit,
    kUSART_TwoStopBits,
    kUSART_OneAndHalfStopBit,
};

static const usart_data_bit_count_t s_databits_map[] = {
    kUSART_8BitsPerChar,
    kUSART_9BitsPerChar,
};

int zc_uart_init(const zc_uart_cfg_t *cfg)
{
    if (!cfg || cfg->id < 1 || cfg->id > UART_INST_MAX) return -1;

    uart_clk_enable(cfg->id);

    uint8_t idx = cfg->id - 1;
    s_uart_base[idx] = s_inst_map[idx];

    usart_config_t usart_cfg;
    USART_GetDefaultConfig(&usart_cfg);

    usart_cfg.baudRate_Bps    = cfg->baudrate;
    usart_cfg.parityMode      = s_parity_map[cfg->parity];
    usart_cfg.stopBitCount    = s_stopbits_map[cfg->stopbits];
    usart_cfg.bitCountPerChar = s_databits_map[cfg->databits];
    usart_cfg.enableTx        = true;
    usart_cfg.enableRx        = true;

    s_uart_clk[idx] = CLOCK_GetFreq(kCLOCK_Fro);
    status_t st = USART_Init(s_uart_base[idx], &usart_cfg, s_uart_clk[idx]);
    return (st == kStatus_Success) ? 0 : -1;
}

int zc_uart_deinit(uint8_t id)
{
    if (id < 1 || id > UART_INST_MAX) return -1;
    USART_Deinit(s_uart_base[id - 1]);
    return 0;
}

int zc_uart_send(uint8_t id, const uint8_t *buf, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > UART_INST_MAX) return -1;
    status_t st = USART_WriteBlocking(s_uart_base[id - 1], buf, len);
    return (st == kStatus_Success) ? 0 : -1;
}

int zc_uart_recv(uint8_t id, uint8_t *buf, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > UART_INST_MAX) return -1;
    status_t st = USART_ReadBlocking(s_uart_base[id - 1], buf, len);
    return (st == kStatus_Success) ? 0 : -1;
}

int zc_uart_recv_byte(uint8_t id, uint8_t *byte, uint32_t timeout_ms)
{
    return zc_uart_recv(id, byte, 1, timeout_ms);
}

#endif /* BSP_USING_UART */
