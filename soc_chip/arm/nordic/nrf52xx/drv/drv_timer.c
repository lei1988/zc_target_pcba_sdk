#include "zc_timer_api.h"
#include "nrf.h"

#ifdef BSP_USING_TIMER

void zc_delay_us(uint32_t us)
{
    volatile uint32_t i;
    uint32_t loop_per_us = (SystemCoreClock / 4000000u);
    while (us--)
    {
        for (i = 0; i < loop_per_us; i++)
        {
            __NOP();
        }
    }
}

void zc_delay_ms(uint32_t ms)
{
    uint32_t i;
    for (i = 0; i < ms; i++)
    {
        zc_delay_us(1000u);
    }
}

int zc_timer_init(const zc_timer_cfg_t *cfg) { (void)cfg; return -1; }
int zc_timer_start(uint8_t id) { (void)id; return -1; }
int zc_timer_stop(uint8_t id) { (void)id; return -1; }
int zc_timer_deinit(uint8_t id) { (void)id; return -1; }

#endif /* BSP_USING_TIMER */
