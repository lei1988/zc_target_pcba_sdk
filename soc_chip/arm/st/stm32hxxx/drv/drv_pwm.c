#include "zc_pwm_api.h"
#include "stm32h7xx_hal.h"
#include <string.h>

#ifdef BSP_USING_PWM

/* STM32F4 APB1 定时器时钟 = 84 MHz（@168MHz 系统时钟） */
#define TIM_APB1_CLK_HZ   84000000UL
/* TIM1/TIM8/TIM9/TIM10/TIM11 挂在 APB2，时钟 = 168 MHz */
#define TIM_APB2_CLK_HZ  168000000UL

#define PWM_INST_MAX  14   /* TIM1~TIM14 */

static TIM_HandleTypeDef s_htim[PWM_INST_MAX];

static TIM_TypeDef * const s_tim_map[] = {
    TIM1, TIM2, TIM3, TIM4, TIM5, TIM6, TIM7,
    TIM8, TIM9, TIM10, TIM11, TIM12, TIM13, TIM14
};

static const uint32_t s_ch_map[] = {
    TIM_CHANNEL_1, TIM_CHANNEL_2, TIM_CHANNEL_3, TIM_CHANNEL_4
};

static void tim_clk_enable(uint8_t id)
{
    switch (id) {
    case 1:  __HAL_RCC_TIM1_CLK_ENABLE();  break;
    case 2:  __HAL_RCC_TIM2_CLK_ENABLE();  break;
    case 3:  __HAL_RCC_TIM3_CLK_ENABLE();  break;
    case 4:  __HAL_RCC_TIM4_CLK_ENABLE();  break;
    case 5:  __HAL_RCC_TIM5_CLK_ENABLE();  break;
    case 8:  __HAL_RCC_TIM8_CLK_ENABLE();  break;
    case 9:  __HAL_RCC_TIM9_CLK_ENABLE();  break;
    case 10: __HAL_RCC_TIM10_CLK_ENABLE(); break;
    case 11: __HAL_RCC_TIM11_CLK_ENABLE(); break;
    case 12: __HAL_RCC_TIM12_CLK_ENABLE(); break;
    case 13: __HAL_RCC_TIM13_CLK_ENABLE(); break;
    case 14: __HAL_RCC_TIM14_CLK_ENABLE(); break;
    default: break;
    }
}

static uint32_t get_tim_clk(uint8_t id)
{
    /* TIM1, TIM8~TIM11 on APB2 */
    return (id == 1 || (id >= 8 && id <= 11)) ? TIM_APB2_CLK_HZ : TIM_APB1_CLK_HZ;
}

int zc_pwm_init(const zc_pwm_cfg_t *cfg)
{
    if (!cfg || cfg->timer_id < 1 || cfg->timer_id > PWM_INST_MAX) return -1;
    if (cfg->channel < 1 || cfg->channel > 4) return -1;

    tim_clk_enable(cfg->timer_id);

    uint32_t clk    = get_tim_clk(cfg->timer_id);
    uint32_t period = (clk / cfg->freq_hz) - 1;
    uint32_t pulse  = (period + 1) * cfg->duty_pct / 100;

    TIM_HandleTypeDef *h = &s_htim[cfg->timer_id - 1];
    memset(h, 0, sizeof(*h));

    h->Instance               = s_tim_map[cfg->timer_id - 1];
    h->Init.Prescaler         = 0;
    h->Init.CounterMode       = TIM_COUNTERMODE_UP;
    h->Init.Period            = period;
    h->Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    h->Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    if (HAL_TIM_PWM_Init(h) != HAL_OK) return -1;

    TIM_OC_InitTypeDef oc = {0};
    oc.OCMode       = TIM_OCMODE_PWM1;
    oc.Pulse        = pulse;
    oc.OCPolarity   = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode   = TIM_OCFAST_DISABLE;
    return (HAL_TIM_PWM_ConfigChannel(h, &oc, s_ch_map[cfg->channel - 1]) == HAL_OK) ? 0 : -1;
}

int zc_pwm_start(uint8_t timer_id, uint8_t channel)
{
    if (timer_id < 1 || timer_id > PWM_INST_MAX || channel < 1 || channel > 4) return -1;
    return (HAL_TIM_PWM_Start(&s_htim[timer_id - 1], s_ch_map[channel - 1]) == HAL_OK) ? 0 : -1;
}

int zc_pwm_stop(uint8_t timer_id, uint8_t channel)
{
    if (timer_id < 1 || timer_id > PWM_INST_MAX || channel < 1 || channel > 4) return -1;
    return (HAL_TIM_PWM_Stop(&s_htim[timer_id - 1], s_ch_map[channel - 1]) == HAL_OK) ? 0 : -1;
}

int zc_pwm_set_duty(uint8_t timer_id, uint8_t channel, uint8_t duty_pct)
{
    if (timer_id < 1 || timer_id > PWM_INST_MAX || channel < 1 || channel > 4) return -1;
    TIM_HandleTypeDef *h = &s_htim[timer_id - 1];
    uint32_t period = h->Instance->ARR;
    __HAL_TIM_SET_COMPARE(h, s_ch_map[channel - 1], (period + 1) * duty_pct / 100);
    return 0;
}

int zc_pwm_set_freq(uint8_t timer_id, uint8_t channel, uint32_t freq_hz)
{
    if (timer_id < 1 || timer_id > PWM_INST_MAX) return -1;
    TIM_HandleTypeDef *h = &s_htim[timer_id - 1];
    uint32_t clk    = get_tim_clk(timer_id);
    uint32_t period = (clk / freq_hz) - 1;
    __HAL_TIM_SET_AUTORELOAD(h, period);
    return 0;
}

int zc_pwm_deinit(uint8_t timer_id, uint8_t channel)
{
    if (timer_id < 1 || timer_id > PWM_INST_MAX) return -1;
    zc_pwm_stop(timer_id, channel);
    HAL_TIM_PWM_DeInit(&s_htim[timer_id - 1]);
    return 0;
}

#endif /* BSP_USING_PWM */
