#include "zc_uart_api.h"
#include "m460.h"
#include <string.h>

#ifdef BSP_USING_UART

#define UART_INST_MAX  6

static UART_T * const s_inst_map[] =
{
    UART0, UART1, UART2, UART3, UART4, UART5
};

static void uart_clk_enable(uint8_t id)
{
    switch (id)
    {
    case 1: CLK_EnableModuleClock(UART0_MODULE); break;
    case 2: CLK_EnableModuleClock(UART1_MODULE); break;
    case 3: CLK_EnableModuleClock(UART2_MODULE); break;
    case 4: CLK_EnableModuleClock(UART3_MODULE); break;
    case 5: CLK_EnableModuleClock(UART4_MODULE); break;
    case 6: CLK_EnableModuleClock(UART5_MODULE); break;
    default: break;
    }
}

int zc_uart_init(const zc_uart_cfg_t *cfg)
{
    if (!cfg || cfg->id < 1 || cfg->id > UART_INST_MAX) return -1;

    uart_clk_enable(cfg->id);

    UART_T *uart = s_inst_map[cfg->id - 1];

    /* Nuvoton UART_Open 参数 */
    uint32_t uart_baudrate = cfg->baudrate;
    uint32_t uart_databits = UART_WORD_LEN_8;  /* M460 仅支持 5~8 位 */
    uint32_t uart_parity   = UART_PARITY_NONE;
    uint32_t uart_stopbits = UART_STOP_BIT_1;

    switch (cfg->parity)
    {
    case ZC_UART_PARITY_EVEN: uart_parity = UART_PARITY_EVEN; break;
    case ZC_UART_PARITY_ODD:  uart_parity = UART_PARITY_ODD;  break;
    default:                  uart_parity = UART_PARITY_NONE; break;
    }

    switch (cfg->stopbits)
    {
    case ZC_UART_STOPBITS_2:  uart_stopbits = UART_STOP_BIT_2;  break;
    default:                  uart_stopbits = UART_STOP_BIT_1;  break;
    }

    /* 打开 UART + 配置数据格式 */
    UART_Open(uart, uart_baudrate);
    UART_SetLineConfig(uart, uart_baudrate, uart_databits, uart_parity, uart_stopbits);

    return 0;
}

int zc_uart_deinit(uint8_t id)
{
    if (id < 1 || id > UART_INST_MAX) return -1;

    UART_Close(s_inst_map[id - 1]);

    return 0;
}

int zc_uart_send(uint8_t id, const uint8_t *buf, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > UART_INST_MAX) return -1;

    uint32_t sent = UART_Write(s_inst_map[id - 1], (uint8_t *)buf, len);

    return (sent == len) ? 0 : -1;
}

int zc_uart_recv(uint8_t id, uint8_t *buf, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > UART_INST_MAX) return -1;

    uint32_t recvd = UART_Read(s_inst_map[id - 1], buf, len);

    return (recvd == len) ? 0 : -1;
}

int zc_uart_recv_byte(uint8_t id, uint8_t *byte, uint32_t timeout_ms)
{
    return zc_uart_recv(id, byte, 1, timeout_ms);
}

#endif /* BSP_USING_UART */
