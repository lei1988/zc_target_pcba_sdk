#include "zc_uart_api.h"
#include "stm32f1xx_hal.h"
#include <string.h>

#ifdef BSP_USING_UART

#define UART_INST_MAX  3   /* F103xB 只有 USART1~USART3 */

static UART_HandleTypeDef s_huart[UART_INST_MAX];
static USART_TypeDef * const s_inst_map[] = { USART1, USART2, USART3 };

static void uart_clk_enable(uint8_t id) {
    switch(id) {
    case 1: __HAL_RCC_USART1_CLK_ENABLE(); break;
    case 2: __HAL_RCC_USART2_CLK_ENABLE(); break;
    case 3: __HAL_RCC_USART3_CLK_ENABLE(); break;
    default: break;
    }
}

static const uint32_t s_stopbits_map[] = {
    USART_STOPBITS_1, USART_STOPBITS_0_5, USART_STOPBITS_2, USART_STOPBITS_1_5 };
static const uint32_t s_parity_map[] = {
    USART_PARITY_NONE, USART_PARITY_EVEN, USART_PARITY_ODD };
static const uint32_t s_databits_map[] = {
    USART_WORDLENGTH_8B, USART_WORDLENGTH_9B };

int zc_uart_init(const zc_uart_cfg_t *cfg) {
    if (!cfg || cfg->id < 1 || cfg->id > UART_INST_MAX) return -1;
    uart_clk_enable(cfg->id);
    UART_HandleTypeDef *h = &s_huart[cfg->id-1];
    memset(h, 0, sizeof(*h));
    h->Instance        = s_inst_map[cfg->id-1];
    h->Init.BaudRate   = cfg->baudrate;
    h->Init.WordLength = s_databits_map[cfg->databits];
    h->Init.StopBits   = s_stopbits_map[cfg->stopbits];
    h->Init.Parity     = s_parity_map[cfg->parity];
    h->Init.Mode       = UART_MODE_TX_RX;
    h->Init.HwFlowCtl  = UART_HWCONTROL_NONE;
    /* F1 无 OverSampling 字段 */
    return (HAL_UART_Init(h) == HAL_OK) ? 0 : -1;
}

int zc_uart_deinit(uint8_t id) {
    if (id<1||id>UART_INST_MAX) return -1;
    HAL_UART_DeInit(&s_huart[id-1]); return 0;
}

int zc_uart_send(uint8_t id, const uint8_t *buf, uint16_t len, uint32_t timeout_ms) {
    if (id<1||id>UART_INST_MAX) return -1;
    return (HAL_UART_Transmit(&s_huart[id-1],(uint8_t*)buf,len,timeout_ms)==HAL_OK)?0:-1;
}

int zc_uart_recv(uint8_t id, uint8_t *buf, uint16_t len, uint32_t timeout_ms) {
    if (id<1||id>UART_INST_MAX) return -1;
    return (HAL_UART_Receive(&s_huart[id-1],buf,len,timeout_ms)==HAL_OK)?0:-1;
}

int zc_uart_recv_byte(uint8_t id, uint8_t *byte, uint32_t timeout_ms) {
    return zc_uart_recv(id, byte, 1, timeout_ms);
}

UART_HandleTypeDef *zc_uart_get_handle(uint8_t id) {
    if (id<1||id>UART_INST_MAX) return NULL;
    return &s_huart[id-1];
}

#endif /* BSP_USING_UART */
