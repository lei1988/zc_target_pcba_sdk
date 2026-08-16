/**
 * @file    drv_uart.c
 * @brief   UART 外设驱动（GD32VF10x, RISC-V）
 *
 * @author  zc_team
 * @date    2026-07-19
 * @version v1.0
 *
 * 使用 GD32VF103 标准库 API 实现 zc_uart_api.h 接口。
 * GD32VF103 支持 USART0 ~ UART4 共 5 个实例。
 */

#include "gd32vf103.h"
#include "zc_uart_api.h"
#include <string.h>

#ifdef BSP_USING_UART

#define UART_INST_MAX  5

static uint32_t const s_inst_map[] = {
    USART0, USART1, USART2, UART3, UART4,
};

static void uart_clk_enable_static(uint8_t id)
{
    switch (id) {
    case 1: rcu_periph_clock_enable(RCU_USART0); break;
    case 2: rcu_periph_clock_enable(RCU_USART1); break;
    case 3: rcu_periph_clock_enable(RCU_USART2); break;
    case 4: rcu_periph_clock_enable(RCU_UART3);  break;
    case 5: rcu_periph_clock_enable(RCU_UART4);  break;
    default: break;
    }
}

static const uint32_t s_stopbits_map[] = {
    USART_STB_1BIT, USART_STB_0_5BIT, USART_STB_2BIT, USART_STB_1_5BIT,
};
static const uint32_t s_parity_map[] = {
    USART_PM_NONE, USART_PM_EVEN, USART_PM_ODD,
};
static const uint32_t s_databits_map[] = {
    USART_WL_8BIT, USART_WL_9BIT,
};

int zc_uart_init(const zc_uart_cfg_t *cfg)
{
    if ((cfg == NULL) || (cfg->id < 1) || (cfg->id > UART_INST_MAX)) return -1;
    uart_clk_enable_static(cfg->id);
    uint32_t usart_periph = s_inst_map[cfg->id - 1];
    usart_deinit(usart_periph);
    usart_baudrate_set(usart_periph, cfg->baudrate);
    usart_word_length_set(usart_periph, s_databits_map[cfg->databits]);
    usart_stop_bit_set(usart_periph, s_stopbits_map[cfg->stopbits]);
    usart_parity_config(usart_periph, s_parity_map[cfg->parity]);
    usart_receive_config(usart_periph, USART_RECEIVE_ENABLE);
    usart_transmit_config(usart_periph, USART_TRANSMIT_ENABLE);
    usart_enable(usart_periph);
    return 0;
}

int zc_uart_deinit(uint8_t id)
{
    if ((id < 1) || (id > UART_INST_MAX)) return -1;
    usart_deinit(s_inst_map[id - 1]);
    return 0;
}

int zc_uart_send(uint8_t id, const uint8_t *buf, uint16_t len, uint32_t timeout_ms)
{
    if ((id < 1) || (id > UART_INST_MAX) || (buf == NULL) || (len == 0)) return -1;
    uint32_t usart_periph = s_inst_map[id - 1];
    uint16_t sent = 0;
    uint32_t timeout_ticks = timeout_ms * 1000U;
    while (sent < len) {
        uint32_t wait = timeout_ticks;
        while ((usart_flag_get(usart_periph, USART_FLAG_TBE) == RESET) && (wait > 0)) wait--;
        if (wait == 0) break;
        usart_data_transmit(usart_periph, (uint8_t)buf[sent]);
        sent++;
    }
    uint32_t wait = timeout_ticks;
    while ((usart_flag_get(usart_periph, USART_FLAG_TC) == RESET) && (wait > 0)) wait--;
    return (int)sent;
}

int zc_uart_recv(uint8_t id, uint8_t *buf, uint16_t len, uint32_t timeout_ms)
{
    if ((id < 1) || (id > UART_INST_MAX) || (buf == NULL) || (len == 0)) return -1;
    uint32_t usart_periph = s_inst_map[id - 1];
    uint16_t received = 0;
    uint32_t timeout_ticks = timeout_ms * 1000U;
    while (received < len) {
        uint32_t wait = timeout_ticks;
        while ((usart_flag_get(usart_periph, USART_FLAG_RBNE) == RESET) && (wait > 0)) wait--;
        if (wait == 0) break;
        buf[received] = (uint8_t)usart_data_receive(usart_periph);
        received++;
    }
    return (int)received;
}

int zc_uart_recv_byte(uint8_t id, uint8_t *byte, uint32_t timeout_ms)
{
    if ((id < 1) || (id > UART_INST_MAX) || (byte == NULL)) return -1;
    uint32_t usart_periph = s_inst_map[id - 1];
    uint32_t timeout_ticks = timeout_ms * 1000U;
    while ((usart_flag_get(usart_periph, USART_FLAG_RBNE) == RESET) && (timeout_ticks > 0)) timeout_ticks--;
    if (timeout_ticks == 0) return -1;
    *byte = (uint8_t)usart_data_receive(usart_periph);
    return 0;
}

#endif /* BSP_USING_UART */
