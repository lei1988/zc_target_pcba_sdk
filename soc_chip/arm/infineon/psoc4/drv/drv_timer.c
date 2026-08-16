#include "zc_timer_api.h"
#include "cy_device.h"
#include "cy_syslib.h"

#ifdef BSP_USING_TIMER

void zc_delay_us(uint32_t us)
{
    Cy_SysLib_DelayUs((uint16_t)us);
}

void zc_delay_ms(uint32_t ms)
{
    Cy_SysLib_Delay(ms);
}

int zc_timer_init(const zc_timer_cfg_t *cfg) { (void)cfg; return -1; }
int zc_timer_start(uint8_t id) { (void)id; return -1; }
int zc_timer_stop(uint8_t id) { (void)id; return -1; }
int zc_timer_deinit(uint8_t id) { (void)id; return -1; }

#endif /* BSP_USING_TIMER */

