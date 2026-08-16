#include "esp32s2_regs.h"
#include <stdint.h>

/* APB_SARADC_CTRL2 bit fields */
#define APB_SARADC_CTRL2_SAR1_IN_PW_S    3
#define APB_SARADC_CTRL2_SAR1_IN_PW_V    0xF
#define APB_SARADC_CTRL2_START_FORCE     BIT(2)
#define APB_SARADC_CTRL2_START           BIT(0)

/* APB_SARADC_CTRL bit fields */
#define APB_SARADC_CTRL_ADC1_ON       BIT(0)
#define APB_SARADC_CTRL_WORK_MODE_S   1
#define APB_SARADC_CTRL_WORK_MODE_V   0x3

/* APB_SARADC_INT_RAW bit fields */
#define APB_SARADC_ADC1_DONE_INT_RAW  BIT(31)
#define APB_SARADC_ADC2_DONE_INT_RAW  BIT(30)

int zc_adc_init(uint32_t id, uint32_t ch)
{
    (void)id;
    /* Enable ADC1, set work mode to single-convert (mode=0) */
    REG_WRITE(APB_SARADC_CTRL_REG, APB_SARADC_CTRL_ADC1_ON);

    /* Configure channel on SAR ADC1 */
    /* STOP_ME=0, START_FORCE=0, START=0 */
    REG_WRITE(APB_SARADC_CTRL2_REG, ((ch & APB_SARADC_CTRL2_SAR1_IN_PW_V) << APB_SARADC_CTRL2_SAR1_IN_PW_S));
    return 0;
}

int zc_adc_deinit(uint32_t id)
{
    (void)id;
    REG_WRITE(APB_SARADC_CTRL_REG, 0);
    return 0;
}

int zc_adc_sample(uint32_t id, uint32_t ch)
{
    (void)id;

    /* Clear previous done interrupt */
    REG_WRITE(APB_SARADC_INT_CLR_REG, APB_SARADC_ADC1_DONE_INT_RAW);

    /* Set channel and start conversion (START_FORCE=1, then START=1) */
    uint32_t ctrl2 = ((ch & APB_SARADC_CTRL2_SAR1_IN_PW_V) << APB_SARADC_CTRL2_SAR1_IN_PW_S);
    REG_WRITE(APB_SARADC_CTRL2_REG, ctrl2 | APB_SARADC_CTRL2_START_FORCE);
    REG_WRITE(APB_SARADC_CTRL2_REG, ctrl2 | APB_SARADC_CTRL2_START_FORCE | APB_SARADC_CTRL2_START);

    /* Wait for conversion done */
    while (!(REG_READ(APB_SARADC_INT_RAW_REG) & APB_SARADC_ADC1_DONE_INT_RAW));

    /* Clear interrupt */
    REG_WRITE(APB_SARADC_INT_CLR_REG, APB_SARADC_ADC1_DONE_INT_RAW);

    /* Read data from FIFO_DATA (lowest 12 bits) */
    return REG_READ(APB_SARADC_FIFO_DATA_REG) & 0xFFF;
}

int zc_adc_sample_mv(uint32_t id, uint32_t ch)
{
    return zc_adc_sample(id, ch) * 3300 / 4095;
}
