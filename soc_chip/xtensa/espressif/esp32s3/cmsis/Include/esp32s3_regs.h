#ifndef ESP32S3_REGS_H
#define ESP32S3_REGS_H
#include <stdint.h>
#include <stddef.h>

#ifndef BIT
#define BIT(nr) (1UL << (nr))
#endif

/* 基地址（来自 ESP-IDF register/soc/soc.h）*/
#define DR_REG_GPIO_BASE      0x60004000
#define DR_REG_UART_BASE      0x60000000
#define REG_SPI_BASE(i)       (0x60002000 + (i) * 0x1000)
#define DR_REG_SPI2_BASE      0x60003000
#define DR_REG_I2C_BASE       0x60013000
#define DR_REG_I2C0_BASE      0x60013000
#define DR_REG_LEDC_BASE      0x60019000
#define DR_REG_APB_SARADC_BASE 0x60040000

/* GPIO 寄存器（来自 gpio_reg.h）*/
#define GPIO_OUT_REG          (DR_REG_GPIO_BASE + 0x0004)
#define GPIO_OUT_W1TS_REG     (DR_REG_GPIO_BASE + 0x0008)
#define GPIO_OUT_W1TC_REG     (DR_REG_GPIO_BASE + 0x000C)
#define GPIO_ENABLE_REG       (DR_REG_GPIO_BASE + 0x0020)
#define GPIO_ENABLE_W1TS_REG  (DR_REG_GPIO_BASE + 0x0024)
#define GPIO_ENABLE_W1TC_REG  (DR_REG_GPIO_BASE + 0x0028)
#define GPIO_IN_REG           (DR_REG_GPIO_BASE + 0x003C)

/* UART 寄存器（来自 uart_reg.h）*/
#define UART_FIFO_REG(i)      (DR_REG_UART_BASE + (i) * 0x10000 + ((i) > 1 ? 0xe000 : 0) + 0x0)
#define UART_CLKDIV_REG(i)    (DR_REG_UART_BASE + (i) * 0x10000 + ((i) > 1 ? 0xe000 : 0) + 0x14)
#define UART_STATUS_REG(i)    (DR_REG_UART_BASE + (i) * 0x10000 + ((i) > 1 ? 0xe000 : 0) + 0x1c)
#define UART_CONF0_REG(i)     (DR_REG_UART_BASE + (i) * 0x10000 + ((i) > 1 ? 0xe000 : 0) + 0x20)
#define UART_CONF1_REG(i)     (DR_REG_UART_BASE + (i) * 0x10000 + ((i) > 1 ? 0xe000 : 0) + 0x24)

/* SPI 寄存器（来自 spi_reg.h）*/
#define SPI_CMD_REG(i)        (REG_SPI_BASE(i) + 0x0)
#define SPI_CLOCK_REG(i)      (REG_SPI_BASE(i) + 0xC)
#define SPI_USER_REG(i)       (REG_SPI_BASE(i) + 0x10)
#define SPI_MOSI_DLEN_REG(i)  (REG_SPI_BASE(i) + 0x38)
#define SPI_MISO_DLEN_REG(i)  (REG_SPI_BASE(i) + 0x3C)
#define SPI_W0_REG(i)         (REG_SPI_BASE(i) + 0x98)

/* SPI register field defines from spi_reg.h */
#define SPI_UPDATE         (BIT(23))
#define SPI_USR            (BIT(24))
#define SPI_USR_COMMAND    (BIT(31))
#define SPI_USR_ADDR       (BIT(30))
#define SPI_USR_DUMMY      (BIT(29))
#define SPI_USR_MISO       (BIT(28))
#define SPI_USR_MOSI       (BIT(27))

/* I2C 寄存器（来自 i2c_reg.h）*/
#define I2C_SCL_LOW_PERIOD_REG    (DR_REG_I2C_BASE + 0x0)
#define I2C_CTR_REG               (DR_REG_I2C_BASE + 0x4)
#define I2C_SR_REG                (DR_REG_I2C_BASE + 0x8)
#define I2C_TO_REG                (DR_REG_I2C_BASE + 0xc)
#define I2C_SLAVE_ADDR_REG        (DR_REG_I2C_BASE + 0x10)
#define I2C_FIFO_ST_REG           (DR_REG_I2C_BASE + 0x14)
#define I2C_FIFO_CONF_REG         (DR_REG_I2C_BASE + 0x18)
#define I2C_DATA_REG              (DR_REG_I2C_BASE + 0x1c)
#define I2C_INT_RAW_REG           (DR_REG_I2C_BASE + 0x20)
#define I2C_INT_CLR_REG           (DR_REG_I2C_BASE + 0x24)
#define I2C_INT_ENA_REG           (DR_REG_I2C_BASE + 0x28)
#define I2C_INT_STATUS_REG        (DR_REG_I2C_BASE + 0x2c)
#define I2C_SDA_HOLD_REG          (DR_REG_I2C_BASE + 0x30)
#define I2C_SDA_SAMPLE_REG        (DR_REG_I2C_BASE + 0x34)
#define I2C_SCL_HIGH_PERIOD_REG   (DR_REG_I2C_BASE + 0x38)
#define I2C_CLK_CONF_REG          (DR_REG_I2C_BASE + 0x54)
#define I2C_COMD0_REG             (DR_REG_I2C_BASE + 0x58)
#define I2C_COMD1_REG             (DR_REG_I2C_BASE + 0x5c)
#define I2C_COMD2_REG             (DR_REG_I2C_BASE + 0x60)
#define I2C_COMD3_REG             (DR_REG_I2C_BASE + 0x64)
#define I2C_COMD4_REG             (DR_REG_I2C_BASE + 0x68)
#define I2C_COMD5_REG             (DR_REG_I2C_BASE + 0x6c)
#define I2C_COMD6_REG             (DR_REG_I2C_BASE + 0x70)
#define I2C_COMD7_REG             (DR_REG_I2C_BASE + 0x74)

/* I2C field defines from i2c_reg.h */
#define I2C_TRANS_START            (BIT(5))
#define I2C_END_DETECT_INT_RAW     (BIT(3))
#define I2C_END_DETECT_INT_CLR     (BIT(3))
#define I2C_ARB_LOST               (BIT(3))
#define I2C_BUS_BUSY               (BIT(4))

/* LEDC PWM 寄存器（来自 ledc_reg.h）*/
#define LEDC_LSCH0_CONF0_REG      (DR_REG_LEDC_BASE + 0x0000)
#define LEDC_LSCH0_HPOINT_REG     (DR_REG_LEDC_BASE + 0x0004)
#define LEDC_LSCH0_DUTY_REG       (DR_REG_LEDC_BASE + 0x0008)
#define LEDC_LSCH0_CONF1_REG      (DR_REG_LEDC_BASE + 0x000c)
#define LEDC_LSCH0_DUTY_R_REG     (DR_REG_LEDC_BASE + 0x0010)
#define LEDC_LSTIMER0_CONF_REG    (DR_REG_LEDC_BASE + 0x00a0)
#define LEDC_LSTIMER0_VALUE_REG   (DR_REG_LEDC_BASE + 0x00a4)
#define LEDC_CONF_REG             (DR_REG_LEDC_BASE + 0x00d0)

/* ADC 寄存器（来自 apb_saradc_reg.h）*/
#define APB_SARADC_CTRL_REG           (DR_REG_APB_SARADC_BASE + 0x0)
#define APB_SARADC_CTRL2_REG          (DR_REG_APB_SARADC_BASE + 0x4)
#define APB_SARADC_FIFO_DATA_REG      (DR_REG_APB_SARADC_BASE + 0xC)
#define APB_SARADC_INT_RAW_REG        (DR_REG_APB_SARADC_BASE + 0x30)
#define APB_SARADC_INT_CLR_REG        (DR_REG_APB_SARADC_BASE + 0x38)

/* 寄存器访问宏 */
#define REG_READ(addr)        (*((volatile uint32_t *)(uintptr_t)(addr)))
#define REG_WRITE(addr, val)  (*((volatile uint32_t *)(uintptr_t)(addr)) = (val))

#define APB_CLK_FREQ 80000000
#define UART_CLK_FREQ 40000000
#endif
