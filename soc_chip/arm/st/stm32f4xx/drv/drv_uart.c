#include "zc_uart_api.h"
#include "stm32f4xx_hal.h"
#include <string.h>

#ifdef BSP_USING_UART

#define UART_INST_MAX  6

static UART_HandleTypeDef s_huart[UART_INST_MAX];  /* 索引 0 = USART1 */

static USART_TypeDef * const s_inst_map[] = {
    USART1, USART2, USART3, UART4, UART5, USART6
};

static void uart_clk_enable(uint8_t id)
{
    switch (id) {
    case 1: __HAL_RCC_USART1_CLK_ENABLE(); break;
    case 2: __HAL_RCC_USART2_CLK_ENABLE(); break;
    case 3: __HAL_RCC_USART3_CLK_ENABLE(); break;
    case 4: __HAL_RCC_UART4_CLK_ENABLE();  break;
    case 5: __HAL_RCC_UART5_CLK_ENABLE();  break;
    case 6: __HAL_RCC_USART6_CLK_ENABLE(); break;
    default: break;
    }
}

/* F4 硬件仅支持 1 / 2 停止位（HAL 未定义 0.5 / 1.5） */
static const uint32_t s_stopbits_map[] = {
    UART_STOPBITS_1, UART_STOPBITS_2
};

static const uint32_t s_parity_map[] = {
    UART_PARITY_NONE, UART_PARITY_EVEN, UART_PARITY_ODD
};

static const uint32_t s_databits_map[] = {
    UART_WORDLENGTH_8B, UART_WORDLENGTH_9B
};

/* 各 UART 实例的默认 TX/RX 引脚及复用编号（ST 标准引脚） */
typedef struct {
    GPIO_TypeDef *tx_port;
    uint16_t      tx_pin;
    GPIO_TypeDef *rx_port;
    uint16_t      rx_pin;
    uint8_t       af;
} uart_pinmap_t;

static const uart_pinmap_t s_pin_map[] = {
    { GPIOA, GPIO_PIN_9,  GPIOA, GPIO_PIN_10, GPIO_AF7_USART1 },  /* USART1 */
    { GPIOA, GPIO_PIN_2,  GPIOA, GPIO_PIN_3,  GPIO_AF7_USART2 },  /* USART2 */
    { GPIOB, GPIO_PIN_10, GPIOB, GPIO_PIN_11, GPIO_AF7_USART3 },  /* USART3 */
    { GPIOA, GPIO_PIN_0,  GPIOA, GPIO_PIN_1,  GPIO_AF8_UART4  },  /* UART4  */
    { GPIOC, GPIO_PIN_12, GPIOD, GPIO_PIN_2,  GPIO_AF8_UART5  },  /* UART5  */
    { GPIOC, GPIO_PIN_6,  GPIOC, GPIO_PIN_7,  GPIO_AF8_USART6 },  /* USART6 */
};

static void uart_gpio_clk_enable(GPIO_TypeDef *port)
{
    if (port == GPIOA)      __HAL_RCC_GPIOA_CLK_ENABLE();
    else if (port == GPIOB) __HAL_RCC_GPIOB_CLK_ENABLE();
    else if (port == GPIOC) __HAL_RCC_GPIOC_CLK_ENABLE();
    else if (port == GPIOD) __HAL_RCC_GPIOD_CLK_ENABLE();
}

/* 配置 UART TX/RX 引脚复用，否则信号不会出现在引脚上 */
static void uart_pinmux_init(uint8_t id)
{
    const uart_pinmap_t *m = &s_pin_map[id - 1];
    GPIO_InitTypeDef cfg = {0};

    uart_gpio_clk_enable(m->tx_port);
    uart_gpio_clk_enable(m->rx_port);

    cfg.Mode      = GPIO_MODE_AF_PP;
    cfg.Pull      = GPIO_PULLUP;
    cfg.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    cfg.Alternate = m->af;

    cfg.Pin = m->tx_pin;
    HAL_GPIO_Init(m->tx_port, &cfg);
    cfg.Pin = m->rx_pin;
    HAL_GPIO_Init(m->rx_port, &cfg);
}

int zc_uart_init(const zc_uart_cfg_t *cfg)
{
    if (!cfg || cfg->id < 1 || cfg->id > UART_INST_MAX) return -1;
    if (cfg->stopbits > ZC_UART_STOPBITS_2) return -1;  /* F4 不支持 0.5/1.5 停止位 */

    uart_clk_enable(cfg->id);
    uart_pinmux_init(cfg->id);

    UART_HandleTypeDef *h = &s_huart[cfg->id - 1];
    memset(h, 0, sizeof(*h));

    h->Instance          = s_inst_map[cfg->id - 1];
    h->Init.BaudRate     = cfg->baudrate;
    h->Init.WordLength   = s_databits_map[cfg->databits];
    h->Init.StopBits     = s_stopbits_map[cfg->stopbits];
    h->Init.Parity       = s_parity_map[cfg->parity];
    h->Init.Mode         = UART_MODE_TX_RX;
    h->Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    h->Init.OverSampling = UART_OVERSAMPLING_16;

    return (HAL_UART_Init(h) == HAL_OK) ? 0 : -1;
}

int zc_uart_deinit(uint8_t id)
{
    if (id < 1 || id > UART_INST_MAX) return -1;
    HAL_UART_DeInit(&s_huart[id - 1]);
    return 0;
}

int zc_uart_send(uint8_t id, const uint8_t *buf, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > UART_INST_MAX) return -1;
    HAL_StatusTypeDef st = HAL_UART_Transmit(&s_huart[id - 1],
                                              (uint8_t *)buf, len, timeout_ms);
    return (st == HAL_OK) ? 0 : -1;
}

int zc_uart_recv(uint8_t id, uint8_t *buf, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > UART_INST_MAX) return -1;
    HAL_StatusTypeDef st = HAL_UART_Receive(&s_huart[id - 1], buf, len, timeout_ms);
    return (st == HAL_OK) ? 0 : -1;
}

int zc_uart_recv_byte(uint8_t id, uint8_t *byte, uint32_t timeout_ms)
{
    return zc_uart_recv(id, byte, 1, timeout_ms);
}

/* 外部可通过此函数获取 HAL 句柄（用于配置 DMA 等）*/
UART_HandleTypeDef *zc_uart_get_handle(uint8_t id)
{
    if (id < 1 || id > UART_INST_MAX) return NULL;
    return &s_huart[id - 1];
}

#endif /* BSP_USING_UART */
