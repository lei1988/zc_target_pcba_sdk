#ifndef __ZC_DAC_API_H
#define __ZC_DAC_API_H

#include <stdint.h>

typedef enum {
    ZC_DAC_ALIGN_12B_R = 0,   /* 12位右对齐（最常用）*/
    ZC_DAC_ALIGN_12B_L = 1,   /* 12位左对齐 */
    ZC_DAC_ALIGN_8B_R  = 2,   /* 8位右对齐 */
} zc_dac_align_t;

typedef struct {
    uint8_t        id;       /* DAC 实例（STM32F4 只有 DAC1，id=1）*/
    uint8_t        channel;  /* 通道（1 或 2，对应 DAC_CH1/CH2）*/
    zc_dac_align_t align;
    uint32_t       vref_mv;  /* 参考电压（mV），通常 3300 */
} zc_dac_cfg_t;

/* 由各芯片 drv/drv_dac.c 实现 */
int zc_dac_init(const zc_dac_cfg_t *cfg);
int zc_dac_deinit(uint8_t id, uint8_t channel);

/* 设置原始数值（0~4095 for 12-bit）*/
int zc_dac_set_value(uint8_t id, uint8_t channel, uint32_t value);

/* 设置毫伏值（内部换算为原始值）*/
int zc_dac_set_mv(uint8_t id, uint8_t channel, uint32_t mv);

#endif /* __ZC_DAC_API_H */
