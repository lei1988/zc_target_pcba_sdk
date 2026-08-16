#include "zc_timer_api.h"
#include "stm32f4xx_hal.h"
#include <string.h>

#ifdef BSP_USING_TIMER

/* 使用基本定时器 TIM6/TIM7 做周期回调；SysTick 做 delay */

#define TIMER_BASIC_MAX  2
static TIM_HandleTypeDef    s_htim_basic[TIMER_BASIC_MAX];
static zc_timer_cb_t        s_callbacks[TIMER_BASIC_MAX];
static void                *s_cb_args[TIMER_BASIC_MAX];

static TIM_TypeDef * const s_basic_map[] = { TIM6, TIM7 };

static void tim_basic_clk_enable(uint8_t idx)
{
    if (idx == 0) { __HAL_RCC_TIM6_CLK_ENABLE(); }
    else          { __HAL_RCC_TIM7_CLK_ENABLE(); }
}

/* id=6 → TIM6 (idx=0), id=7 → TIM7 (idx=1) */
static int id_to_idx(uint8_t id)
{
    if (id == 6) return 0;
    if (id == 7) return 1;
    return -1;
}

int zc_timer_init(const zc_timer_cfg_t *cfg)
{
    if (!cfg) return -1;
    int idx = id_to_idx(cfg->id);
    if (idx < 0) return -1;

    tim_basic_clk_enable((uint8_t)idx);
    s_callbacks[idx] = cfg->callback;
    s_cb_args[idx]   = cfg->arg;

    /* APB1 定时器时钟 84 MHz，prescaler=83 → 1 MHz 计数，period=period_us-1 */
    TIM_HandleTypeDef *h = &s_htim_basic[idx];
    memset(h, 0, sizeof(*h));
    h->Instance               = s_basic_map[idx];
    h->Init.Prescaler         = 84 - 1;           /* 1 MHz tick */
    h->Init.CounterMode       = TIM_COUNTERMODE_UP;
    h->Init.Period            = cfg->period_us - 1;
    h->Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;

    if (HAL_TIM_Base_Init(h) != HAL_OK) return -1;

    if (cfg->callback) {
        /* 使能更新中断 */
        HAL_NVIC_SetPriority((idx == 0) ? TIM6_DAC_IRQn : TIM7_IRQn, 5, 0);
        HAL_NVIC_EnableIRQ  ((idx == 0) ? TIM6_DAC_IRQn : TIM7_IRQn);
    }
    return 0;
}

int zc_timer_start(uint8_t id)
{
    int idx = id_to_idx(id);
    if (idx < 0) return -1;
    if (s_callbacks[idx])
        return (HAL_TIM_Base_Start_IT(&s_htim_basic[idx]) == HAL_OK) ? 0 : -1;
    return (HAL_TIM_Base_Start(&s_htim_basic[idx]) == HAL_OK) ? 0 : -1;
}

int zc_timer_stop(uint8_t id)
{
    int idx = id_to_idx(id);
    if (idx < 0) return -1;
    if (s_callbacks[idx])
        HAL_TIM_Base_Stop_IT(&s_htim_basic[idx]);
    else
        HAL_TIM_Base_Stop(&s_htim_basic[idx]);
    return 0;
}

int zc_timer_deinit(uint8_t id)
{
    int idx = id_to_idx(id);
    if (idx < 0) return -1;
    zc_timer_stop(id);
    HAL_TIM_Base_DeInit(&s_htim_basic[idx]);
    s_callbacks[idx] = NULL;
    s_cb_args[idx]   = NULL;
    return 0;
}

/* TIM6 / TIM7 中断处理 */
void TIM6_DAC_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&s_htim_basic[0]);
}

void TIM7_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&s_htim_basic[1]);
}

/* HAL 周期回调 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    for (int i = 0; i < TIMER_BASIC_MAX; i++) {
        if (htim->Instance == s_basic_map[i] && s_callbacks[i]) {
            s_callbacks[i](s_cb_args[i]);
        }
    }
}

/* 延时函数（依赖 HAL SysTick，HAL_Init 后即可用）*/
void zc_delay_ms(uint32_t ms)
{
    HAL_Delay(ms);
}

void zc_delay_us(uint32_t us)
{
    /* 基于 DWT 计数器（需在 SystemClock_Config 后使能 DWT）*/
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = us * (SystemCoreClock / 1000000UL);
    while ((DWT->CYCCNT - start) < ticks);
}

#endif /* BSP_USING_TIMER */
