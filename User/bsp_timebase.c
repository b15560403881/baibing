/*
 * bsp_timebase.c - 基于 SysTick 24 位自由运行计数器的微秒时基
 *   SysTick 时钟 = HCLK = 72MHz，不分频、不产生中断，递减计数。
 *   Timebase_Ticks() 返回自初始化以来经过的时钟周期数（0xFFFFFF 回绕）。
 */
#include "bsp_timebase.h"

static uint32_t s_cycles_per_us = 72U;

void Timebase_Init(void)
{
    SysTick->CTRL = 0U;
    SysTick->LOAD = 0xFFFFFFU;
    SysTick->VAL  = 0U;
    /* CLKSOURCE=1: HCLK；ENABLE=1；TICKINT=0 不产生中断 */
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
    s_cycles_per_us = SystemCoreClock / 1000000U;
    if (s_cycles_per_us == 0U)
    {
        s_cycles_per_us = 72U;
    }
}

uint32_t Timebase_Ticks(void)
{
    /* SysTick 递减，换算为递增计数：0xFFFFFF - VAL */
    return (0xFFFFFFU - (SysTick->VAL & 0xFFFFFFU)) & 0xFFFFFFU;
}

uint32_t Timebase_Elapsed(uint32_t start_ticks)
{
    return (Timebase_Ticks() - start_ticks) & 0xFFFFFFU;
}

void DelayUs(uint32_t us)
{
    uint32_t start = Timebase_Ticks();
    uint32_t ticks = us * s_cycles_per_us;

    while (Timebase_Elapsed(start) < ticks)
    {
    }
}

void DelayMs(uint32_t ms)
{
    while (ms--)
    {
        DelayUs(1000U);
    }
}