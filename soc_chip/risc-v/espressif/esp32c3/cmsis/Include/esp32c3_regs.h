#ifndef ESP32C3_REGS_H
#define ESP32C3_REGS_H
#include <stdint.h>

/* 寄存器基地址 (from reg_base.h in ESP-IDF) */
#define DR_REG_GPIO_BASE       0x60004000ULL
#define DR_REG_UART_BASE       0x60000000ULL
#define DR_REG_SPI2_BASE       0x60024000ULL
#define DR_REG_I2C_EXT_BASE    0x60013000ULL
#define DR_REG_LEDC_BASE       0x60019000ULL
#define DR_REG_APB_SARADC_BASE 0x60040000ULL

/* GPIO 寄存器偏移 */
#define GPIO_OUT_REG          0x0004
#define GPIO_OUT_W1TS_REG     0x0008
#define GPIO_OUT_W1TC_REG     0x000C
#define GPIO_ENABLE_REG       0x0020
#define GPIO_ENABLE_W1TS_REG  0x0024
#define GPIO_ENABLE_W1TC_REG  0x0028
#define GPIO_IN_REG           0x003C
#define GPIO_PIN0_REG         0x0074
#define GPIO_STATUS_REG       0x0044
#define GPIO_STATUS_W1TS_REG  0x0048
#define GPIO_STATUS_W1TC_REG  0x004C

/* UART (UART0 base = 0x60000000, UART1 base = 0x60010000, stride = 0x10000) */
#define UART_FIFO_REG         0x0000
#define UART_CONF0_REG        0x0020
#define UART_CONF1_REG        0x0024
#define UART_CLKDIV_REG       0x0038
#define UART_STATUS_REG       0x001C
#define UART_CLK_CONF_REG     0x0034
#define UART_INT_RAW_REG      0x0004
#define UART_INT_CLR_REG      0x0010

/* SPI (GPSPI2 base = 0x60024000) */
#define SPI_CMD_REG           0x0000
#define SPI_CLOCK_REG         0x0010
#define SPI_USER_REG          0x0014
#define SPI_USER1_REG         0x0018
#define SPI_MOSI_DLEN_REG     0x0020
#define SPI_MISO_DLEN_REG     0x0024
#define SPI_W0_REG            0x0080
#define SPI_W1_REG            0x0084
#define SPI_W2_REG            0x0088
#define SPI_DMA_CONF_REG      0x0030
#define SPI_DMA_OUT_LINK_REG  0x0038

/* I2C (I2C_EXT base = 0x60013000) */
#define I2C_SCL_LOW_REG       0x0020
#define I2C_SCL_HIGH_REG      0x0024
#define I2C_CONF_REG          0x0040
#define I2C_STATUS_REG        0x0054
#define I2C_ADDR_REG          0x0058
#define I2C_CMD_REG           0x005C
#define I2C_DATA_REG          0x0060
#define I2C_CTRL_REG          0x0044
#define I2C_FIFO_CONF_REG     0x0068

/* LEDC PWM (base = 0x60019000) */
#define LEDC_CONF_REG         0x0000
#define LEDC_TIMER_CONF_REG   0x0008
#define LEDC_DUTY_REG         0x0010
#define LEDC_HPOINT_REG       0x0004
#define LEDC_DUTY_R_REG       0x0010
#define LEDC_CONF1_REG        0x000C
#define LEDC_MST_CONF_REG     0x00B8

/* ADC (APB_SARADC base = 0x60040000) */
#define SARADC_CTRL_REG       0x0000
#define SARADC_CTRL2_REG      0x0004
#define SARADC_FIFO_REG       0x0008
#define SARADC_FIFO_RES_REG   0x0010
#define SARADC_INT_RAW_REG    0x0024
#define SARADC_INT_CLR_REG    0x0028
#define SARADC_STATUS_REG     0x000C
#define SARADC_CONF_REG       0x0014

/* 寄存器访问宏（安全指针转换） */
#define REG_ADDR(addr)        ((volatile uint32_t *)(uintptr_t)(addr))
#define REG_READ(addr)        (*REG_ADDR(addr))
#define REG_WRITE(addr, val)  (*REG_ADDR(addr) = (val))

/* GPIO 快捷访问宏 */
#define GPIO_OUT_ADDR(bank)   (DR_REG_GPIO_BASE + GPIO_OUT_REG)
#define GPIO_IN_ADDR(bank)    (DR_REG_GPIO_BASE + GPIO_IN_REG)
#define GPIO_W1TS_ADDR(bank)  (DR_REG_GPIO_BASE + GPIO_OUT_W1TS_REG)
#define GPIO_W1TC_ADDR(bank)  (DR_REG_GPIO_BASE + GPIO_OUT_W1TC_REG)
#define GPIO_EN_W1TS_ADDR(b)  (DR_REG_GPIO_BASE + GPIO_ENABLE_W1TS_REG)
#define GPIO_EN_W1TC_ADDR(b)  (DR_REG_GPIO_BASE + GPIO_ENABLE_W1TC_REG)
#define GPIO_STATUS_ADDR(b)   (DR_REG_GPIO_BASE + GPIO_STATUS_REG)
#define GPIO_STATUS_W1TS(b)   (DR_REG_GPIO_BASE + GPIO_STATUS_W1TS_REG)
#define GPIO_STATUS_W1TC(b)   (DR_REG_GPIO_BASE + GPIO_STATUS_W1TC_REG)

/* UART 快捷访问宏 (UART id: 0,1) */
#define UART_BASE_ADDR(id)    (DR_REG_UART_BASE + (id) * 0x10000)
#define UART_FIFO_ADDR(id)    (UART_BASE_ADDR(id) + UART_FIFO_REG)
#define UART_CLKDIV_ADDR(id)  (UART_BASE_ADDR(id) + UART_CLKDIV_REG)
#define UART_STATUS_ADDR(id)  (UART_BASE_ADDR(id) + UART_STATUS_REG)
#define UART_CONF0_ADDR(id)   (UART_BASE_ADDR(id) + UART_CONF0_REG)
#define UART_CONF1_ADDR(id)   (UART_BASE_ADDR(id) + UART_CONF1_REG)

#endif
