#include "esp32s2_regs.h"
#include <stdint.h>

/*
 * ESP32-S3 LEDC PWM driver.
 *
 * Uses Low-Speed channel 0 + Low-Speed timer 0.
 * LEDC_LSCH0_CONF0_REG = base + 0x0000 (channel config: duty cycle, hpoint, timer_sel)
 * LEDC_LSCH0_DUTY_REG  = base + 0x0008 (duty value register)
 * LEDC_LSTIMER0_CONF_REG = base + 0x00a0 (timer config: divider, bit width, clock source)
 * LEDC_LSTIMER0_VALUE_REG = base + 0x00a4 (timer value, read-only)
 * LEDC_CONF_REG = base + 0x00d0 (global LEDC control: PLL clock, speed)
 */

/* LS channel 0 CONF0 bit fields */
#define LEDC_LSCH0_CLK_SEL_S    24
#define LEDC_LSCH0_CLK_SEL_V    0x3
#define LEDC_LSCH0_SIG_OUT_EN_S  17
#define LEDC_LSCH0_IDLE_LV_S     16
#define LEDC_LSCH0_TIMER_SEL_S   13
#define LEDC_LSCH0_TIMER_SEL_V   0x7
#define LEDC_LSCH0_DUTY_START_S  10
#define LEDC_LSCH0_DUTY_NUM_S    4
#define LEDC_LSCH0_DUTY_CYCLE_S  0
#define LEDC_LSCH0_DUTY_M_S      8

#define LEDC_LSCH0_DUTY_START    BIT(10)
#define LEDC_LSCH0_SIG_OUT_EN    BIT(17)

/* LS timer 0 CONF bit fields */
#define LEDC_LSTIMER0_DIV_NUM_S  10
#define LEDC_LSTIMER0_DIV_NUM_V  0x3FFFF
#define LEDC_LSTIMER0_CLK_SEL_S  8
#define LEDC_LSTIMER0_CLK_SEL_V  0x3
#define LEDC_LSTIMER0_TICK_SEL_S 7
#define LEDC_LSTIMER0_LIMIT_S    0
#define LEDC_LSTIMER0_LIMIT_V    0x7FFF

/* LEDC_CONF_REG bit fields */
#define LEDC_CONF_PLL_CLK_EN     BIT(1)
#define LEDC_CONF_SPLIT_CLK_EN   BIT(0)

/* LEDC_DUTY register: duty value in bit [19:0] */
#define LEDC_DUTY_VAL_S 0
#define LEDC_DUTY_VAL_V 0xFFFFF

int zc_pwm_init(uint32_t id, uint32_t freq, uint32_t duty_percent)
{
    (void)id;
    uint32_t timer_div, clk_src;
    uint32_t timer_limit;
    uint32_t duty_val;

    /* Select clock: use APB_CLK (80 MHz, clk_sel=1 for LS timer REF_TICK) */
    clk_src = 1; /* REF_TICK = 1 MHz, clk_sel=1 */

    /* Timer frequency = source_clk / (div_num + 2) */
    /* With REF_TICK=1MHz, duty resolution up to 10 bits (1024) */
    timer_div = 1;
    timer_limit = 1023;

    if (freq > 0 && duty_percent > 100) duty_percent = 100;

    /* Calculate timer divider to achieve desired frequency */
    /* LS timer clk = REF_TICK=1MHz or APB_CLK */
    /* We use REF_TICK (1 MHz) for simplicity */
    if (freq > 0) {
        timer_div = 1000000 / (freq * (timer_limit + 1));
        if (timer_div < 1) timer_div = 1;
        if (timer_div > 0x3FFFF) timer_div = 0x3FFFF;
    }

    /* Configure timer 0 */
    uint32_t timer_conf = ((timer_div & LEDC_LSTIMER0_DIV_NUM_V) << LEDC_LSTIMER0_DIV_NUM_S) |
                          ((clk_src & LEDC_LSTIMER0_CLK_SEL_V) << LEDC_LSTIMER0_CLK_SEL_S) |
                          (timer_limit & LEDC_LSTIMER0_LIMIT_V);
    REG_WRITE(LEDC_LSTIMER0_CONF_REG, timer_conf);

    /* Configure channel: no special duty cycles, output enable, timer_sel=0 */
    duty_val = (duty_percent * timer_limit) / 100;
    if (duty_val > LEDC_DUTY_VAL_V) duty_val = LEDC_DUTY_VAL_V;

    /* Write duty first, then configure channel */
    REG_WRITE(LEDC_LSCH0_DUTY_R_REG, (duty_val & LEDC_DUTY_VAL_V) << LEDC_DUTY_VAL_S);

    /* Enable channel: timer_sel=0, signal output, duty start */
    uint32_t ch_conf = (0 << LEDC_LSCH0_TIMER_SEL_S) |
                        LEDC_LSCH0_SIG_OUT_EN |
                        LEDC_LSCH0_DUTY_START;
    REG_WRITE(LEDC_LSCH0_CONF0_REG, ch_conf);

    /* Enable LEDC PLL clock */
    REG_WRITE(LEDC_CONF_REG, LEDC_CONF_PLL_CLK_EN | LEDC_CONF_SPLIT_CLK_EN);

    return 0;
}

int zc_pwm_deinit(uint32_t id)
{
    (void)id;
    REG_WRITE(LEDC_LSCH0_CONF0_REG, 0);
    REG_WRITE(LEDC_LSTIMER0_CONF_REG, 0);
    return 0;
}

int zc_pwm_start(uint32_t id)
{
    (void)id;
    uint32_t conf = REG_READ(LEDC_LSCH0_CONF0_REG);
    conf |= LEDC_LSCH0_SIG_OUT_EN | LEDC_LSCH0_DUTY_START;
    REG_WRITE(LEDC_LSCH0_CONF0_REG, conf);
    return 0;
}

int zc_pwm_stop(uint32_t id)
{
    (void)id;
    uint32_t conf = REG_READ(LEDC_LSCH0_CONF0_REG);
    conf &= ~LEDC_LSCH0_SIG_OUT_EN;
    REG_WRITE(LEDC_LSCH0_CONF0_REG, conf);
    return 0;
}

int zc_pwm_set_freq(uint32_t id, uint32_t freq)
{
    (void)id;
    if (freq == 0) return 0;
    uint32_t timer_div = 1000000 / (freq * 1024);
    if (timer_div < 1) timer_div = 1;
    if (timer_div > 0x3FFFF) timer_div = 0x3FFFF;
    uint32_t timer_conf = REG_READ(LEDC_LSTIMER0_CONF_REG);
    timer_conf &= ~(LEDC_LSTIMER0_DIV_NUM_V << LEDC_LSTIMER0_DIV_NUM_S);
    timer_conf |= ((timer_div & LEDC_LSTIMER0_DIV_NUM_V) << LEDC_LSTIMER0_DIV_NUM_S);
    REG_WRITE(LEDC_LSTIMER0_CONF_REG, timer_conf);
    return 0;
}

int zc_pwm_set_duty(uint32_t id, uint32_t duty_percent)
{
    (void)id;
    uint32_t timer_conf = REG_READ(LEDC_LSTIMER0_CONF_REG);
    uint32_t limit = timer_conf & LEDC_LSTIMER0_LIMIT_V;
    if (limit == 0) limit = 1023;
    if (duty_percent > 100) duty_percent = 100;
    uint32_t duty_val = (duty_percent * limit) / 100;
    if (duty_val > LEDC_DUTY_VAL_V) duty_val = LEDC_DUTY_VAL_V;
    REG_WRITE(LEDC_LSCH0_DUTY_R_REG, (duty_val & LEDC_DUTY_VAL_V) << LEDC_DUTY_VAL_S);
    REG_WRITE(LEDC_LSCH0_CONF0_REG, REG_READ(LEDC_LSCH0_CONF0_REG) | LEDC_LSCH0_DUTY_START);
    return 0;
}
