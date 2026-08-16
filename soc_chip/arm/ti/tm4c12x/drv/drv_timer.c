#include "zc_timer_api.h"
#include "sysctl.h"

#ifdef BSP_USING_TIMER

void zc_delay_us(uint32_t us)
{
    uint32_t clk = SysCtlClockGet();
    SysCtlDelay((clk / 3000000u) * us);
}

void zc_delay_ms(uint32_t ms)
{
    uint32_t i;
    for (i = 0; i < ms; i++) {
        zc_delay_us(1000u);
    }
}

/* 周期定时器：TM4C123 无独立基本定时器，暂不实现 */
int zc_timer_init(const zc_timer_cfg_t *cfg) { (void)cfg; return -1; }
int zc_timer_start(uint8_t id) { (void)id; return -1; }
int zc_timer_stop(uint8_t id) { (void)id; return -1; }
int zc_timer_deinit(uint8_t id) { (void)id; return -1; }

#endif /* BSP_USING_TIMER */
