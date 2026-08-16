#ifndef __ZC_ADC_API_H
#define __ZC_ADC_API_H

#include <stdint.h>

typedef enum {
    ZC_ADC_SAMPLETIME_3    = 0,
    ZC_ADC_SAMPLETIME_15   = 1,
    ZC_ADC_SAMPLETIME_28   = 2,
    ZC_ADC_SAMPLETIME_56   = 3,
    ZC_ADC_SAMPLETIME_84   = 4,
    ZC_ADC_SAMPLETIME_112  = 5,
    ZC_ADC_SAMPLETIME_144  = 6,
    ZC_ADC_SAMPLETIME_480  = 7,
} zc_adc_sampletime_t;

typedef struct {
    uint8_t              id;          /* ADC 实例编号（ADC1=1, ADC2=2, ADC3=3）*/
    uint8_t              channel;     /* ADC 通道号 0~18 */
    zc_adc_sampletime_t  sampletime;
    uint32_t             vref_mv;     /* 参考电压（mV），通常 3300 */
} zc_adc_cfg_t;

/* 由各芯片 drv/drv_adc.c 实现 */
int zc_adc_init(const zc_adc_cfg_t *cfg);
int zc_adc_deinit(uint8_t id);

/* 采样一次，返回原始 ADC 值（0~4095 for 12-bit）*/
int zc_adc_sample(uint8_t id, uint8_t channel, uint32_t *raw);

/* 采样并转换为毫伏值 */
int zc_adc_sample_mv(uint8_t id, uint8_t channel, uint32_t *mv);

#endif /* __ZC_ADC_API_H */
