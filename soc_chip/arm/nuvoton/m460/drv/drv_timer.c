#include "zc_timer_api.h"
#include "m460.h"
#include "clk.h"

#ifdef BSP_USING_TIMER

void zc_delay_us(uint32_t us)
{
    CLK_SysTickDelay(us);
}

void zc_delay_ms(uint32_t ms)
{
    CLK_SysTickLongDelay(ms * 1000u);
}

int zc_timer_init(const zc_timer_cfg_t *cfg) { (void)cfg; return -1; }
int zc_timer_start(uint8_t id) { (void)id; return -1; }
int zc_timer_stop(uint8_t id) { (void)id; return -1; }
int zc_timer_deinit(uint8_t id) { (void)id; return -1; }

#endif /* BSP_USING_TIMER */
