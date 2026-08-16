#ifndef __ZC_LCD_API_H
#define __ZC_LCD_API_H

#include <stdint.h>

typedef enum {
    ZC_LCD_IF_FSMC  = 0,   /* FSMC/FMC 并行总线接口（8080 协议）*/
    ZC_LCD_IF_SPI   = 1,   /* SPI 串行接口 */
    ZC_LCD_IF_LTDC  = 2,   /* LTDC RGB 并行接口（STM32F4/F7 高端型号）*/
} zc_lcd_if_t;

typedef struct {
    uint8_t      if_type;    /* 接口类型 zc_lcd_if_t */
    uint16_t     width;      /* 屏幕宽度（像素）*/
    uint16_t     height;     /* 屏幕高度（像素）*/
    /* FSMC 接口参数 */
    uint8_t      fsmc_bank;  /* FSMC Bank 编号（1~4）*/
    uint32_t     cmd_addr;   /* 命令寄存器地址 */
    uint32_t     data_addr;  /* 数据寄存器地址 */
    /* SPI 接口参数 */
    uint8_t      spi_id;     /* SPI 实例 */
    uint32_t     dc_pin;     /* D/C 引脚（zc_pin_def.h 编码）*/
    uint32_t     rst_pin;    /* 复位引脚 */
    uint32_t     cs_pin;     /* 片选引脚 */
} zc_lcd_cfg_t;

/* 由各芯片 drv/drv_lcd.c 实现 */
int  zc_lcd_init(const zc_lcd_cfg_t *cfg);
int  zc_lcd_deinit(void);
void zc_lcd_write_cmd(uint16_t cmd);
void zc_lcd_write_data(uint16_t data);
void zc_lcd_set_cursor(uint16_t x, uint16_t y);
void zc_lcd_fill(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);
void zc_lcd_draw_pixel(uint16_t x, uint16_t y, uint16_t color);
void zc_lcd_flush(const uint16_t *buf, uint16_t x, uint16_t y, uint16_t w, uint16_t h);
void zc_lcd_backlight(uint8_t on);

#endif /* __ZC_LCD_API_H */
