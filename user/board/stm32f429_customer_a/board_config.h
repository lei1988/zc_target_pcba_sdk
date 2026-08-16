#ifndef __BOARD_CONFIG_H
#define __BOARD_CONFIG_H

/*
 * PCBA 外设引脚配置表
 *
 * 客户：Customer A
 * 主芯片：STM32F429ZIT6 (Cortex-M4, 180MHz, 2MB Flash, 256KB RAM)
 * 操作系统：RT-Thread
 * 生成日期：2026-06-28
 *
 * 注意：修改本文件后需运行 tools/gen_board_config_table.py 重新生成 board_config.md
 */

/* ====================================================================
 * 1. 电机控制（FOC + SVPWM）
 *    算法：FOC（磁场定向控制）
 *    调制：SVPWM（三相空间矢量）
 *    反馈：电流（ADC）+ 转速（编码器/霍尔）
 * ==================================================================== */

/* --- SVPWM 三相 PWM 输出（TIM1 高级定时器，互补输出）--- */
#define BOARD_MOTOR_TIM             (1)          /* TIM1 */
#define BOARD_MOTOR_PWM_FREQ_HZ     (20000)      /* 20kHz 载波频率 */
#define BOARD_MOTOR_DEADTIME_NS     (500)        /* 死区时间 500ns */

#define BOARD_MOTOR_UH_PIN          ZC_PE9       /* TIM1_CH1  UH 上桥 */
#define BOARD_MOTOR_UH_AF           (1)          /* GPIO_AF1_TIM1 */
#define BOARD_MOTOR_UL_PIN          ZC_PE8       /* TIM1_CH1N UL 下桥 */
#define BOARD_MOTOR_UL_AF           (1)

#define BOARD_MOTOR_VH_PIN          ZC_PE11      /* TIM1_CH2  VH 上桥 */
#define BOARD_MOTOR_VH_AF           (1)
#define BOARD_MOTOR_VL_PIN          ZC_PE10      /* TIM1_CH2N VL 下桥 */
#define BOARD_MOTOR_VL_AF           (1)

#define BOARD_MOTOR_WH_PIN          ZC_PE13      /* TIM1_CH3  WH 上桥 */
#define BOARD_MOTOR_WH_AF           (1)
#define BOARD_MOTOR_WL_PIN          ZC_PE12      /* TIM1_CH3N WL 下桥 */
#define BOARD_MOTOR_WL_AF           (1)

/* --- 电流采样（ADC，三相电流 Ia/Ib/Ic）--- */
/* 采用下桥采样：在 TIM1 刹车时刻触发 ADC，通过注入通道采样 */
#define BOARD_MOTOR_ADC_ID          (1)          /* ADC1 */
#define BOARD_MOTOR_IA_PIN          ZC_PC0       /* ADC1_IN10  Ia 电流 */
#define BOARD_MOTOR_IA_CHANNEL      (10)
#define BOARD_MOTOR_IB_PIN          ZC_PC1       /* ADC1_IN11  Ib 电流 */
#define BOARD_MOTOR_IB_CHANNEL      (11)
#define BOARD_MOTOR_IC_PIN          ZC_PC2       /* ADC1_IN12  Ic 电流（可由 Ia+Ib 计算，备用）*/
#define BOARD_MOTOR_IC_CHANNEL      (12)
#define BOARD_MOTOR_VBUS_PIN        ZC_PC3       /* ADC1_IN13  母线电压采样 */
#define BOARD_MOTOR_VBUS_CHANNEL    (13)

/* --- 转速反馈（编码器模式，TIM2 或 TIM5）--- */
#define BOARD_MOTOR_ENC_TIM         (2)          /* TIM2 编码器接口 */
#define BOARD_MOTOR_ENC_A_PIN       ZC_PA0       /* TIM2_CH1 编码器A相 */
#define BOARD_MOTOR_ENC_A_AF        (1)          /* GPIO_AF1_TIM2 */
#define BOARD_MOTOR_ENC_B_PIN       ZC_PA1       /* TIM2_CH2 编码器B相 */
#define BOARD_MOTOR_ENC_B_AF        (1)

/* --- 电机故障/使能控制（GPIO）--- */
#define BOARD_MOTOR_EN_PIN          ZC_PD10      /* 驱动器使能（高电平有效）*/
#define BOARD_MOTOR_FAULT_PIN       ZC_PD11      /* 故障输入（低电平触发中断）*/
#define BOARD_MOTOR_FAULT_IRQn      (EXTI15_10_IRQn)

/* ====================================================================
 * 2. 显示屏（RGB888 并行接口，STM32F429 LTDC）
 *    分辨率：待客户确认（示例 800×480）
 *    接口：LTDC（LCD-TFT Display Controller）
 * ==================================================================== */

#define BOARD_LCD_WIDTH             (800)
#define BOARD_LCD_HEIGHT            (480)
#define BOARD_LCD_PIXEL_FORMAT      (0)          /* LTDC_PIXEL_FORMAT_RGB888 */

/* LTDC 时序参数（根据屏幕 datasheet 填写，单位：pixel clock） */
#define BOARD_LCD_HSYNC             (10)
#define BOARD_LCD_VSYNC             (2)
#define BOARD_LCD_HBP               (20)
#define BOARD_LCD_VBP               (2)
#define BOARD_LCD_HFP               (10)
#define BOARD_LCD_VFP               (4)
#define BOARD_LCD_CLK_HZ            (33000000)   /* LTDC 像素时钟 33MHz */

/* LTDC 控制信号 */
#define BOARD_LCD_HSYNC_PIN         ZC_PC6       /* LTDC_HSYNC    AF14 */
#define BOARD_LCD_VSYNC_PIN         ZC_PA4       /* LTDC_VSYNC    AF14 */
#define BOARD_LCD_DE_PIN            ZC_PF10      /* LTDC_DE       AF14 */
#define BOARD_LCD_CLK_PIN           ZC_PG7       /* LTDC_CLK      AF14 */
#define BOARD_LCD_AF                (14)         /* GPIO_AF14_LTDC */

/* LTDC 数据线 R[7:2]（RGB888 取高6位） */
#define BOARD_LCD_R2_PIN            ZC_PC10
#define BOARD_LCD_R3_PIN            ZC_PB0
#define BOARD_LCD_R4_PIN            ZC_PH4       /* 备用引脚，避让 USB_OTG_FS_DM(PA11) */
#define BOARD_LCD_R5_PIN            ZC_PH5       /* 备用引脚，避让 USB_OTG_FS_DP(PA12) */
#define BOARD_LCD_R6_PIN            ZC_PB1
#define BOARD_LCD_R7_PIN            ZC_PG6

/* LTDC 数据线 G[7:2] */
#define BOARD_LCD_G2_PIN            ZC_PA6
#define BOARD_LCD_G3_PIN            ZC_PG10
#define BOARD_LCD_G4_PIN            ZC_PB10
#define BOARD_LCD_G5_PIN            ZC_PB11
#define BOARD_LCD_G6_PIN            ZC_PC7
#define BOARD_LCD_G7_PIN            ZC_PD3

/* LTDC 数据线 B[7:2] */
#define BOARD_LCD_B2_PIN            ZC_PD6
#define BOARD_LCD_B3_PIN            ZC_PG11
#define BOARD_LCD_B4_PIN            ZC_PG12
#define BOARD_LCD_B5_PIN            ZC_PA3
#define BOARD_LCD_B6_PIN            ZC_PB8
#define BOARD_LCD_B7_PIN            ZC_PB9

/* 背光控制（PWM 可调光，或直接 GPIO）*/
#define BOARD_LCD_BL_PIN            ZC_PD13      /* 背光 GPIO，高电平开 */

/* ====================================================================
 * 3. 外部 SPI Flash
 *    芯片：W25Q128（示例，16MB）
 *    接口：SPI5（STM32F429 高速 SPI，挂在 APB2 84MHz）
 * ==================================================================== */

#define BOARD_FLASH_SPI_ID          (5)          /* SPI5 */
#define BOARD_FLASH_SPI_MAX_HZ      (42000000)   /* 42MHz（SPI5 APB2/2）*/

#define BOARD_FLASH_SCK_PIN         ZC_PF7       /* SPI5_SCK  AF5 */
#define BOARD_FLASH_MISO_PIN        ZC_PF8       /* SPI5_MISO AF5 */
#define BOARD_FLASH_MOSI_PIN        ZC_PF9       /* SPI5_MOSI AF5 */
#define BOARD_FLASH_SPI_AF          (5)          /* GPIO_AF5_SPI5 */
#define BOARD_FLASH_CS_PIN          ZC_PF6       /* 片选（软件控制，低有效）*/

/* ====================================================================
 * 4. RGB 三色 LED（PWM 调光）
 *    接口：TIM3（3通道，APB1 90MHz）
 *    频率：1kHz（1ms 周期），256级灰阶
 * ==================================================================== */

#define BOARD_LED_TIM               (3)          /* TIM3 */
#define BOARD_LED_PWM_FREQ_HZ       (1000)       /* 1kHz PWM 频率 */

#define BOARD_LED_R_PIN             ZC_PB4       /* TIM3_CH1  红色 AF2 */
#define BOARD_LED_R_CHANNEL         (1)
#define BOARD_LED_G_PIN             ZC_PB5       /* TIM3_CH2  绿色 AF2 */
#define BOARD_LED_G_CHANNEL         (2)
#define BOARD_LED_B_PIN             ZC_PC8       /* TIM3_CH3  蓝色 AF2，备用引脚，避让 LTDC_R3(PB0) */
#define BOARD_LED_B_CHANNEL         (3)
#define BOARD_LED_AF                (2)          /* GPIO_AF2_TIM3 */

/* LED 极性（0=共阳极 高电平亮，1=共阴极 低电平亮）*/
#define BOARD_LED_ACTIVE_HIGH       (0)          /* 共阳：占空比越大越亮 */

/* ====================================================================
 * 5. USB
 *    接口：USB OTG FS（全速，USB-B 或 Micro-B 接口）
 *    STM32F429 内置 USB OTG FS，固定使用 PA11/PA12
 * ==================================================================== */

#define BOARD_USB_OTG_ID            (1)          /* USB_OTG_FS */
#define BOARD_USB_DM_PIN            ZC_PA11      /* USB_OTG_FS_DM  固定引脚 AF10 */
#define BOARD_USB_DP_PIN            ZC_PA12      /* USB_OTG_FS_DP  固定引脚 AF10 */
#define BOARD_USB_AF                (10)         /* GPIO_AF10_OTG_FS */
/* VBUS 检测（可选，悬空则不检测）*/
#define BOARD_USB_VBUS_PIN          ZC_PA9       /* USB_OTG_FS_VBUS */

/* ====================================================================
 * 6. 光照度传感器（I2C 接口）
 *    芯片：BH1750FVI（常见光照传感器，I2C 地址 0x23 或 0x5C）
 *    接口：I2C1（APB1 45MHz，400kHz Fast mode）
 * ==================================================================== */

#define BOARD_LIGHT_I2C_ID          (1)          /* I2C1 */
#define BOARD_LIGHT_I2C_SPEED       ZC_I2C_SPEED_FAST  /* 400kHz */
#define BOARD_LIGHT_I2C_ADDR        (0x23)       /* BH1750 ADDR=GND */

#define BOARD_LIGHT_SCL_PIN         ZC_PB6       /* I2C1_SCL AF4 */
#define BOARD_LIGHT_SDA_PIN         ZC_PB7       /* I2C1_SDA AF4 */
#define BOARD_LIGHT_I2C_AF          (4)          /* GPIO_AF4_I2C1 */

#endif /* __BOARD_CONFIG_H */
