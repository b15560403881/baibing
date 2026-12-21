/*
 * bsp_dht11.c - DHT11 单总线温湿度传感器驱动
 *   使用 bsp_timebase 的 72MHz SysTick 周期计数测量单总线时序。
 *   支持运行时切换数据引脚（main 在 PE6/PB6/PC4/PC13 间自动探测）。
 */
#include "bsp_dht11.h"
#include "bsp_timebase.h"

static GPIO_TypeDef *s_port = DHT11_GPIO_PORT;
static uint16_t      s_pin  = DHT11_GPIO_PIN;

static uint32_t DHT11_CyclesPerUs(void)
{
    uint32_t c = SystemCoreClock / 1000000U;
    return (c == 0U) ? 72U : c;
}

static void DHT11_EnableClock(GPIO_TypeDef *port)
{
    if      (port == GPIOA) RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    else if (port == GPIOB) RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    else if (port == GPIOC) RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    else if (port == GPIOD) RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD, ENABLE);
    else if (port == GPIOE) RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOE, ENABLE);
    else if (port == GPIOF) RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOF, ENABLE);
    else if (port == GPIOG) RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOG, ENABLE);
    else { }
}

static void DHT11_ModeOut(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin   = s_pin;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_Init(s_port, &g);
}

static void DHT11_ModeIn(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin   = s_pin;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    g.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_Init(s_port, &g);
}

void DHT11_SetPin(GPIO_TypeDef *port, uint16_t pin)
{
    s_port = port;
    s_pin  = pin;
    DHT11_EnableClock(port);
    DHT11_ModeOut();
    GPIO_SetBits(s_port, s_pin);
    DelayMs(2U);
}

void DHT11_Init(void)
{
    DHT11_SetPin(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
}

void DHT11_Start(void)
{
    DHT11_ModeOut();
    GPIO_ResetBits(s_port, s_pin);
}

/* 等待引脚变为 level，超时 timeout_us 微秒，成功返回 1 */
static uint8_t DHT11_WaitLevel(uint8_t level, uint32_t timeout_us)
{
    uint32_t start = Timebase_Ticks();
    uint32_t limit = timeout_us * DHT11_CyclesPerUs();

    while (Timebase_Elapsed(start) < limit)
    {
        if (GPIO_ReadInputDataBit(s_port, s_pin) == level)
        {
            return 1U;
        }
    }
    return 0U;
}

uint8_t DHT11_ReadAfterStart(DHT11_Data_TypeDef *data)
{
    uint8_t bits[5] = {0U, 0U, 0U, 0U, 0U};
    uint8_t i;
    uint8_t idx;

    DHT11_ModeIn();                         /* 释放总线，靠上拉保持高电平 */

    /* 传感器应答：约 80us 低 -> 约 80us 高 -> 开始输出数据（低 50us） */
    if (!DHT11_WaitLevel(0U, 120U)) return DHT11_ERROR;
    if (!DHT11_WaitLevel(1U, 200U)) return DHT11_ERROR;
    if (!DHT11_WaitLevel(0U, 200U)) return DHT11_ERROR;

    for (i = 0U; i < 40U; i++)
    {
        uint32_t t0, dur;
        uint8_t  bit;

        if (!DHT11_WaitLevel(1U, 120U)) return DHT11_ERROR;   /* 等 50us 低电平结束 */
        t0 = Timebase_Ticks();
        if (!DHT11_WaitLevel(0U, 150U)) return DHT11_ERROR;   /* 测量高电平宽度 */
        dur = Timebase_Elapsed(t0);
        bit = (dur > (40U * DHT11_CyclesPerUs())) ? 1U : 0U;  /* >40us 为 1 */

        idx = (uint8_t)(i >> 3);
        bits[idx] = (uint8_t)((bits[idx] << 1) | bit);
    }

    if ((uint8_t)(bits[0] + bits[1] + bits[2] + bits[3]) != bits[4])
    {
        return DHT11_ERROR;
    }

    data->humi_int = bits[0];
    data->humi_dec = bits[1];
    data->temp_int = bits[2];
    data->temp_dec = bits[3];
    return DHT11_OK;
}

uint8_t DHT11_Read(DHT11_Data_TypeDef *data)
{
    DHT11_Start();
    DelayMs(20U);
    return DHT11_ReadAfterStart(data);
}