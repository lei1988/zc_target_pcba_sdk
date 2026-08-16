#include "zc_uart_api.h"
#include "tm4c12x_hal_conf.h"
#include <string.h>

#ifdef BSP_USING_UART

#define UART_INST_MAX  8

/* TM4C12x UART 基址映射表 */
static uint32_t const s_inst_map[] = {
    UART0_BASE,
    UART1_BASE,
    UART2_BASE,
    UART3_BASE,
    UART4_BASE,
    UART5_BASE,
    UART6_BASE,
    UART7_BASE,
};

static void uart_clk_enable(uint8_t id)
{
    switch (id) {
    case 1: SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0); break;
    case 2: SysCtlPeripheralEnable(SYSCTL_PERIPH_UART1); break;
    case 3: SysCtlPeripheralEnable(SYSCTL_PERIPH_UART2); break;
    case 4: SysCtlPeripheralEnable(SYSCTL_PERIPH_UART3); break;
    case 5: SysCtlPeripheralEnable(SYSCTL_PERIPH_UART4); break;
    case 6: SysCtlPeripheralEnable(SYSCTL_PERIPH_UART5); break;
    case 7: SysCtlPeripheralEnable(SYSCTL_PERIPH_UART6); break;
    case 8: SysCtlPeripheralEnable(SYSCTL_PERIPH_UART7); break;
    default: break;
    }
}

static const uint32_t s_stopbits_map[] = {
    UART_CONFIG_STOP_ONE,      /* ZC_UART_STOPBITS_1   = 0 */
    UART_CONFIG_STOP_ONE,      /* ZC_UART_STOPBITS_0_5 = 1 (TM4C 不支持 0.5) */
    UART_CONFIG_STOP_TWO,      /* ZC_UART_STOPBITS_2   = 2 */
    UART_CONFIG_STOP_TWO,      /* ZC_UART_STOPBITS_1_5 = 3 (TM4C 不支持 1.5) */
};

static const uint32_t s_parity_map[] = {
    UART_CONFIG_PAR_NONE,      /* ZC_UART_PARITY_NONE = 0 */
    UART_CONFIG_PAR_EVEN,      /* ZC_UART_PARITY_EVEN = 1 */
    UART_CONFIG_PAR_ODD,       /* ZC_UART_PARITY_ODD  = 2 */
};

static const uint32_t s_databits_map[] = {
    UART_CONFIG_WLEN_8,        /* ZC_UART_DATABITS_8 = 0 */
    UART_CONFIG_WLEN_8,        /* ZC_UART_DATABITS_9 = 1 (TM4C 不支持 9 位数据位) */
};

int zc_uart_init(const zc_uart_cfg_t *cfg)
{
    if (!cfg || cfg->id < 1 || cfg->id > UART_INST_MAX) return -1;

    uart_clk_enable(cfg->id);

    uint32_t ui32Base = s_inst_map[cfg->id - 1];

    /* 先禁用 UART 以进行配置 */
    UARTDisable(ui32Base);

    /* 配置 UART：时钟、波特率、数据位、停止位、校验位 */
    uint32_t ui32Config = (s_databits_map[cfg->databits] |
                           s_parity_map[cfg->parity] |
                           s_stopbits_map[cfg->stopbits]);

    UARTConfigSetExpClk(ui32Base, SysCtlClockGet(), cfg->baudrate, ui32Config);

    /* 使能 UART */
    UARTEnable(ui32Base);

    return 0;
}

int zc_uart_deinit(uint8_t id)
{
    if (id < 1 || id > UART_INST_MAX) return -1;

    uint32_t ui32Base = s_inst_map[id - 1];
    UARTDisable(ui32Base);
    return 0;
}

int zc_uart_send(uint8_t id, const uint8_t *buf, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > UART_INST_MAX || !buf) return -1;

    uint32_t ui32Base = s_inst_map[id - 1];
    uint32_t tick_start = 0;
    uint32_t tick_now  = 0;

    if (timeout_ms != 0xFFFFFFFF) {
        tick_start = SysTickValueGet();
    }

    for (uint16_t i = 0; i < len; i++) {
        /* 等待发送 FIFO 不满 */
        while (UARTBusy(ui32Base)) {
            if (timeout_ms != 0xFFFFFFFF) {
                tick_now = SysTickValueGet();
                if ((tick_now - tick_start) > timeout_ms) return -1;
            }
        }
        UARTCharPut(ui32Base, buf[i]);
    }

    /* 等待发送完成 */
    while (UARTBusy(ui32Base)) {
        if (timeout_ms != 0xFFFFFFFF) {
            tick_now = SysTickValueGet();
            if ((tick_now - tick_start) > timeout_ms) return -1;
        }
    }

    return 0;
}

int zc_uart_recv(uint8_t id, uint8_t *buf, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > UART_INST_MAX || !buf) return -1;

    uint32_t ui32Base = s_inst_map[id - 1];
    uint32_t tick_start = 0;
    uint32_t tick_now  = 0;

    if (timeout_ms != 0xFFFFFFFF) {
        tick_start = SysTickValueGet();
    }

    for (uint16_t i = 0; i < len; i++) {
        /* 等待数据可用 */
        while (!UARTCharsAvail(ui32Base)) {
            if (timeout_ms != 0xFFFFFFFF) {
                tick_now = SysTickValueGet();
                if ((tick_now - tick_start) > timeout_ms) return -1;
            }
        }
        buf[i] = (uint8_t)UARTCharGet(ui32Base);
    }

    return 0;
}

int zc_uart_recv_byte(uint8_t id, uint8_t *byte, uint32_t timeout_ms)
{
    return zc_uart_recv(id, byte, 1, timeout_ms);
}

#endif /* BSP_USING_UART */
