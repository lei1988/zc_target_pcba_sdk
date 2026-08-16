#include "zc_lcd_api.h"
#include "zc_gpio_api.h"
#include "zc_spi_api.h"
#include "stm32f4xx_hal.h"
#include <string.h>

#ifdef BSP_USING_LCD

static zc_lcd_cfg_t s_lcd_cfg;
static uint8_t      s_initialized = 0;

/* ================================================================
 * FSMC/FMC 接口（8080 并行总线，适用于 ILI9341 等常见屏）
 * ================================================================ */
static void fsmc_write_cmd(uint16_t cmd)
{
    *(__IO uint16_t *)(s_lcd_cfg.cmd_addr) = cmd;
}

static void fsmc_write_data(uint16_t data)
{
    *(__IO uint16_t *)(s_lcd_cfg.data_addr) = data;
}

/* ================================================================
 * SPI 接口（适用于 ST7789/ST7735 等小屏）
 * ================================================================ */
static void spi_write_cmd(uint16_t cmd)
{
    zc_gpio_write(s_lcd_cfg.dc_pin, 0);   /* DC=0：命令 */
    uint8_t b = (uint8_t)cmd;
    zc_spi_send(s_lcd_cfg.spi_id, &b, 1, 10);
    zc_gpio_write(s_lcd_cfg.dc_pin, 1);   /* DC=1：数据 */
}

static void spi_write_data(uint16_t data)
{
    uint8_t buf[2] = { (uint8_t)(data >> 8), (uint8_t)(data & 0xFF) };
    zc_spi_send(s_lcd_cfg.spi_id, buf, 2, 10);
}

/* ================================================================
 * 公共接口
 * ================================================================ */

int zc_lcd_init(const zc_lcd_cfg_t *cfg)
{
    if (!cfg) return -1;
    memcpy(&s_lcd_cfg, cfg, sizeof(s_lcd_cfg));

    if (cfg->if_type == ZC_LCD_IF_FSMC) {
        /* FSMC 时钟由板级初始化（HAL_SRAM_Init 等），此处不重复初始化 */
    } else if (cfg->if_type == ZC_LCD_IF_SPI) {
        /* DC / RST / CS 引脚已由 zc_gpio_init 在板级初始化 */
        if (cfg->rst_pin) {
            zc_gpio_write(cfg->rst_pin, 0);
            HAL_Delay(20);
            zc_gpio_write(cfg->rst_pin, 1);
            HAL_Delay(120);
        }
    } else if (cfg->if_type == ZC_LCD_IF_LTDC) {
        /* LTDC 初始化较为复杂，需要板级配置时序参数，此处预留 */
    }

    s_initialized = 1;
    return 0;
}

int zc_lcd_deinit(void)
{
    s_initialized = 0;
    return 0;
}

void zc_lcd_write_cmd(uint16_t cmd)
{
    if (!s_initialized) return;
    if (s_lcd_cfg.if_type == ZC_LCD_IF_FSMC)
        fsmc_write_cmd(cmd);
    else if (s_lcd_cfg.if_type == ZC_LCD_IF_SPI)
        spi_write_cmd(cmd);
}

void zc_lcd_write_data(uint16_t data)
{
    if (!s_initialized) return;
    if (s_lcd_cfg.if_type == ZC_LCD_IF_FSMC)
        fsmc_write_data(data);
    else if (s_lcd_cfg.if_type == ZC_LCD_IF_SPI)
        spi_write_data(data);
}

/* 设置光标（写入窗口地址命令，适用于 ILI9341 */
void zc_lcd_set_cursor(uint16_t x, uint16_t y)
{
    zc_lcd_write_cmd(0x2A);   /* Column Address Set */
    zc_lcd_write_data(x >> 8);
    zc_lcd_write_data(x & 0xFF);
    zc_lcd_write_data((s_lcd_cfg.width - 1) >> 8);
    zc_lcd_write_data((s_lcd_cfg.width - 1) & 0xFF);

    zc_lcd_write_cmd(0x2B);   /* Page Address Set */
    zc_lcd_write_data(y >> 8);
    zc_lcd_write_data(y & 0xFF);
    zc_lcd_write_data((s_lcd_cfg.height - 1) >> 8);
    zc_lcd_write_data((s_lcd_cfg.height - 1) & 0xFF);

    zc_lcd_write_cmd(0x2C);   /* Memory Write */
}

void zc_lcd_draw_pixel(uint16_t x, uint16_t y, uint16_t color)
{
    zc_lcd_set_cursor(x, y);
    zc_lcd_write_data(color);
}

void zc_lcd_fill(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    uint32_t pixels = (uint32_t)(x1 - x0 + 1) * (y1 - y0 + 1);
    zc_lcd_set_cursor(x0, y0);
    for (uint32_t i = 0; i < pixels; i++)
        zc_lcd_write_data(color);
}

void zc_lcd_flush(const uint16_t *buf, uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    if (!buf) return;
    uint32_t pixels = (uint32_t)w * h;
    zc_lcd_set_cursor(x, y);

    if (s_lcd_cfg.if_type == ZC_LCD_IF_FSMC) {
        for (uint32_t i = 0; i < pixels; i++)
            fsmc_write_data(buf[i]);
    } else if (s_lcd_cfg.if_type == ZC_LCD_IF_SPI) {
        /* 16-bit color：高字节先发 */
        for (uint32_t i = 0; i < pixels; i++) {
            uint8_t d[2] = { (uint8_t)(buf[i] >> 8), (uint8_t)(buf[i] & 0xFF) };
            zc_spi_send(s_lcd_cfg.spi_id, d, 2, 10);
        }
    }
}

void zc_lcd_backlight(uint8_t on)
{
    /* 背光 GPIO 需在板级定义并通过 zc_gpio_init 初始化；此处不硬编码引脚 */
    (void)on;
}

#endif /* BSP_USING_LCD */
