#include "esp32c3_regs.h"
#include <stdint.h>

#define ADC_BASE DR_REG_APB_SARADC_BASE

int zc_adc_init(uint32_t id, uint32_t ch)
{
    (void)id;
    REG_WRITE(ADC_BASE + SARADC_CTRL_REG, 0);
    REG_WRITE(ADC_BASE + SARADC_CTRL2_REG, (ch << 3) | (1 << 0));
    REG_WRITE(ADC_BASE + SARADC_CTRL_REG, 1);
    return 0;
}

int zc_adc_deinit(uint32_t id) { (void)id; return 0; }

int zc_adc_sample(uint32_t id, uint32_t ch)
{
    (void)id;
    REG_WRITE(ADC_BASE + SARADC_CTRL2_REG, (ch << 3) | (1 << 2));
    REG_WRITE(ADC_BASE + SARADC_CTRL2_REG, (ch << 3) | (1 << 2) | (1 << 0));
    while (!(REG_READ(ADC_BASE + SARADC_INT_RAW_REG) & 1));
    REG_WRITE(ADC_BASE + SARADC_INT_CLR_REG, 1);
    return REG_READ(ADC_BASE + SARADC_FIFO_REG) & 0xFFF;
}

int zc_adc_sample_mv(uint32_t id, uint32_t ch)
{
    return zc_adc_sample(id, ch) * 3300 / 4095;
}
