#ifndef ESP32C3_HAL_CONF_H
#define ESP32C3_HAL_CONF_H

/* ESP32-C3 HAL Configuration */

/* GPIO */
#define SOC_GPIO_PIN_COUNT      22
#define SOC_GPIO_SUPPORTED      1

/* UART */
#define SOC_UART_NUM            2
#define SOC_UART_SUPPORTED      1
#define SOC_UART_FIFO_LEN       128

/* SPI */
#define SOC_SPI_PERIPH_NUM      2
#define SOC_GPSPI_SUPPORTED     1
#define SOC_SPI_MAXIMUM_BUFFER_SIZE  64

/* I2C */
#define SOC_I2C_NUM             1
#define SOC_HP_I2C_NUM          1
#define SOC_I2C_SUPPORTED       1

/* LEDC (PWM) */
#define SOC_LEDC_SUPPORTED      1
#define SOC_LEDC_TIMER_NUM      4
#define SOC_LEDC_CHANNEL_NUM    6
#define SOC_LEDC_TIMER_BIT_WIDTH 14

/* ADC */
#define SOC_ADC_SUPPORTED       1
#define SOC_ADC_PERIPH_NUM      2
#define SOC_ADC_CHANNEL_NUM(periph) ((periph==0)? 5 : 1)
#define SOC_ADC_ATTEN_NUM       4

/* CPU */
#define SOC_CPU_CORES_NUM       1
#define SOC_CPU_INTR_NUM        32

/* Clocks */
#define APB_CLK_FREQ            80000000
#define XTAL_CLK_FREQ           40000000

#endif /* ESP32C3_HAL_CONF_H */
