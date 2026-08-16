#include "esp32s3_regs.h"
#include "zc_uart_api.h"
#include <stdint.h>

/* GPIO 交换矩阵：将 UART 信号路由到 GPIO 引脚 */
#define GPIO_FUNCn_OUT_SEL_CFG_REG(n)  (0x60004530 + (n) * 4)
#define GPIO_FUNCn_IN_SEL_CFG_REG(n)   (0x60004578 + (n) * 4)

/* UART 信号映射到 GPIO 输出 */
#define U0TXD_OUT_IDX  43  /* U0TXD 对应 GPIO 交换矩阵输出索引 */
#define U0RXD_IN_IDX   44  /* U0RXD 对应 GPIO 交换矩阵输入索引 */

/* IO_MUX 基址（每个 GPIO 4 字节偏移） */
#define IO_MUX_GPIO(n)  (0x60009004 + (n) * 4)

/* UART 默认引脚 */
#define UART0_TX_PIN    43
#define UART0_RX_PIN    44

int zc_uart_init(const zc_uart_cfg_t *cfg)
{
    if (!cfg) return -1;
    uint32_t id = (uint32_t)(cfg->id - 1);  /* 契约 id 从 1 开始，寄存器索引从 0 开始 */
    if (id > 2) return -1;
    uint32_t baud = cfg->baudrate;
    if (baud == 0) return -1;

    /* 1. IO_MUX 配置：设置 GPIO43/44 为 UART 功能 */
    if (id == 0) {
        uint32_t iomux_tx = REG_READ(IO_MUX_GPIO(UART0_TX_PIN));
        uint32_t iomux_rx = REG_READ(IO_MUX_GPIO(UART0_RX_PIN));

        iomux_tx &= ~(7 << 12);
        iomux_rx &= ~(7 << 12);
        iomux_tx |= (2 << 12);  /* FUNC_U0TXD = 2 */
        iomux_rx |= (2 << 12);  /* FUNC_U0RXD = 2 */
        iomux_tx |= (1 << 9);   /* FUN_IE 输入使能 */
        iomux_rx |= (1 << 9);

        REG_WRITE(IO_MUX_GPIO(UART0_TX_PIN), iomux_tx);
        REG_WRITE(IO_MUX_GPIO(UART0_RX_PIN), iomux_rx);

        /* 2. GPIO 交换矩阵路由 UART TX 到 GPIO 输出 */
        REG_WRITE(GPIO_FUNCn_OUT_SEL_CFG_REG(UART0_TX_PIN), U0TXD_OUT_IDX);
        REG_WRITE(GPIO_FUNCn_IN_SEL_CFG_REG(UART0_RX_PIN), U0RXD_IN_IDX);
    }

    /* 3. UART 波特率配置 */
    uint32_t div = UART_CLK_FREQ / baud;
    REG_WRITE(UART_CLKDIV_REG(id), div & 0xFFF);
    REG_WRITE(UART_FIFO_REG(id), 0);
    REG_WRITE(UART_CONF0_REG(id), (1U << 7)); /* TX 使能 */
    REG_WRITE(UART_CONF1_REG(id), 0);

    return 0;
}

int zc_uart_deinit(uint8_t id) { (void)id; return 0; }

int zc_uart_send(uint8_t id, const uint8_t *buf, uint16_t len, uint32_t timeout_ms)
{
    (void)timeout_ms;
    if (!buf || len == 0) return -1;
    uint32_t u = (uint32_t)(id - 1);
    if (u > 2) return -1;
    for (uint32_t i = 0; i < len; i++) {
        while ((REG_READ(UART_STATUS_REG(u)) >> 16) & 0xFF);
        REG_WRITE(UART_FIFO_REG(u), buf[i]);
    }
    return (int)len;
}

int zc_uart_recv(uint8_t id, uint8_t *buf, uint16_t len, uint32_t timeout_ms)
{
    if (!buf || len == 0) return -1;
    uint32_t u = (uint32_t)(id - 1);
    if (u > 2) return -1;
    uint32_t cnt = 0;
    uint32_t timeout = timeout_ms ? timeout_ms : 1000U;
    while (cnt < len && timeout > 0) {
        if (REG_READ(UART_STATUS_REG(u)) & 0x3FF) {
            buf[cnt++] = REG_READ(UART_FIFO_REG(u)) & 0xFF;
        } else {
            timeout--;
        }
    }
    return (int)cnt;
}

int zc_uart_recv_byte(uint8_t id, uint8_t *byte, uint32_t timeout_ms)
{
    if (!byte) return -1;
    uint32_t u = (uint32_t)(id - 1);
    if (u > 2) return -1;
    uint32_t timeout = timeout_ms ? timeout_ms : 1000U;
    while (timeout > 0) {
        if (REG_READ(UART_STATUS_REG(u)) & 0x3FF) {
            *byte = REG_READ(UART_FIFO_REG(u)) & 0xFF;
            return 0;
        }
        timeout--;
    }
    return -1;
}