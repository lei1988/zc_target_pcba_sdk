/**
 * @file    rt_tick_stub.c
 * @brief   自测可执行文件专用的 RT-Thread tick 桩函数
 *
 * board.c 的 HAL_GetTick() 调用 rt_tick_get()，这个符号正常情况下由客户工程
 * 已经链接的真实 RT-Thread 内核提供；本仓库交付给客户的静态库不包含、也不
 * 应该包含这个符号的实现，避免和客户工程里的真实实现发生重复定义冲突。
 *
 * 本文件只用于本机自测可执行文件：没有真实 RT-Thread 内核参与链接时，用
 * SysTick 计数模拟一个最小可用的毫秒计时源，仅用于让 board.c 能够链接并
 * 跑起来，不代表真实产品行为。
 */
#include <stdint.h>

static volatile uint32_t s_tick_ms;

/** @brief 由 SysTick_Handler 每 1ms 调用一次，驱动自测用的模拟 tick 计数 */
void rt_tick_increase(void)
{
    s_tick_ms++;
}

/** @brief 供 board.c 的 HAL_GetTick() 调用，返回自测用的模拟毫秒计数 */
uint32_t rt_tick_get(void)
{
    return s_tick_ms;
}

/** @brief SysTick 中断服务函数：HAL_InitTick() 配置 SysTick 为 1ms 周期后触发 */
void SysTick_Handler(void)
{
    rt_tick_increase();
}
