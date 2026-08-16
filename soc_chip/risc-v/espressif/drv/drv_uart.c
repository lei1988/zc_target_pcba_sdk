#include "zc_uart_api.h"
#if defined(BSP_USING_UART) && (defined(SOC_ESP32) || defined(SOC_ESP32S2) || defined(SOC_ESP32S3))
#include "driver/uart.h"
#include "driver/gpio.h"

#define ZC_UART_MAX 3
static uart_port_t s_uart_map[ZC_UART_MAX] = {UART_NUM_0, UART_NUM_1, UART_NUM_2};

int zc_uart_init(uint32_t id, uint32_t baud)
{
    if (id >= ZC_UART_MAX) return -1;
    uart_config_t cfg = {0};
    cfg.baud_rate = baud;
    cfg.data_bits = UART_DATA_8_BITS;
    cfg.parity = UART_PARITY_DISABLE;
    cfg.stop_bits = UART_STOP_BITS_1;
    cfg.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
    cfg.source_clk = UART_SCLK_APB;
    esp_err_t err = uart_param_config(s_uart_map[id], &cfg);
    uart_set_pin(s_uart_map[id], UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    uart_driver_install(s_uart_map[id], 256, 0, 0, NULL, 0);
    return (err == ESP_OK) ? 0 : -1;
}

int zc_uart_deinit(uint32_t id)
{
    if (id >= ZC_UART_MAX) return -1;
    uart_driver_delete(s_uart_map[id]);
    return 0;
}

int zc_uart_send(uint32_t id, const uint8_t *data, uint32_t len)
{
    if (id >= ZC_UART_MAX) return -1;
    return uart_write_bytes(s_uart_map[id], data, len);
}

int zc_uart_recv(uint32_t id, uint8_t *data, uint32_t len)
{
    if (id >= ZC_UART_MAX) return -1;
    return uart_read_bytes(s_uart_map[id], data, len, 0);
}

int zc_uart_recv_byte(uint32_t id, uint8_t *byte)
{
    if (id >= ZC_UART_MAX) return -1;
    int r = uart_read_bytes(s_uart_map[id], byte, 1, 0);
    return (r > 0) ? 0 : -1;
}
#endif