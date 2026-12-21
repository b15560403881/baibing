/*
 * bsp_touch.c - 野火 3.2 寸电阻触摸屏（XPT2046）触摸检测
 *   只用 PENIRQ(PE4) 电平判断“是否触摸”，不需要读取坐标。
 *   PE4 上拉输入：按下为低电平，松手为高电平。
 */
#include "bsp_touch.h"

static uint8_t s_down_cnt = 0U;     /* 连续检测到低电平的次数 */
static uint8_t s_fired    = 0U;     /* 本次按下是否已经上报过 */

void Touch_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD | RCC_APB2Periph_GPIOE, ENABLE);

    /* XPT2046 的 SPI 引脚：CS=PD13, CLK=PE0, MOSI=PE2, MISO=PE3
       不使用 SPI 读坐标，保持 CS 为高（片选无效）、时钟低即可 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_13;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_2;
    GPIO_Init(GPIOE, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_3;
    GPIO_Init(GPIOE, &GPIO_InitStructure);

    GPIO_SetBits(GPIOD, GPIO_Pin_13);       /* CS 拉高，XPT2046 待机 */
    GPIO_ResetBits(GPIOE, GPIO_Pin_0);      /* CLK = 0 */
    GPIO_SetBits(GPIOE, GPIO_Pin_2);        /* MOSI = 1 */

    /* PENIRQ = PE4 上拉输入 */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_4;
    GPIO_Init(GPIOE, &GPIO_InitStructure);

    s_down_cnt = 0U;
    s_fired    = 0U;
}

uint8_t Touch_Scan(void)
{
    if (GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_4) == Bit_RESET)
    {
        if (s_down_cnt < 10U)
        {
            s_down_cnt++;
        }
        /* 连续 2 次（约 20ms）为低判断为一次真实按下 */
        if ((s_down_cnt >= 2U) && (s_fired == 0U))
        {
            s_fired = 1U;
            return 1U;
        }
    }
    else
    {
        s_down_cnt = 0U;
        s_fired    = 0U;
    }
    return 0U;
}