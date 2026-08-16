#ifndef __ZC_TIMER_API_H
#define __ZC_TIMER_API_H

#include <stdint.h>

typedef void (*zc_timer_cb_t)(void *arg);

typedef struct {
    uint8_t        id;          /* 定时器编号（TIM6=6, TIM7=7 等基本定时器）*/
    uint32_t       period_us;   /* 定时周期（微秒）*/
    zc_timer_cb_t  callback;    /* 超时回调，NULL 则只做延时 */
    void          *arg;         /* 回调参数 */
} zc_timer_cfg_t;

/* 由各芯片 drv/drv_timer.c 实现 */
int zc_timer_init(const zc_timer_cfg_t *cfg);
int zc_timer_deinit(uint8_t id);
int zc_timer_start(uint8_t id);
int zc_timer_stop(uint8_t id);

/* 阻塞延时，精度依赖 SysTick */
void zc_delay_ms(uint32_t ms);
void zc_delay_us(uint32_t us);

#endif /* __ZC_TIMER_API_H */
