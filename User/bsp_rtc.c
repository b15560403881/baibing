/*
 * bsp_rtc.c - 野火指南者（STM32F103VET6）片上 RTC 走时
 *   时钟源：HSE/128 = 62500Hz，分频 62500 得到 1Hz。
 *   首次上电（备份域无标记）用固件编译时刻 __DATE__/__TIME__ 初始化，
 *   之后依靠备份域持续走时；未接 CR1220 电池时每次断电重新从编译时刻开始。
 *   计数器 = 自 2000-01-01 00:00:00 起的秒数。
 */
#include "bsp_rtc.h"
#include <stdio.h>

#define RTC_MAGIC           0xA5A5U
#define RTC_BKP_DR          BKP_DR1
#define SECONDS_PER_DAY     86400UL

static uint8_t RTC_IsLeap(uint16_t y)
{
    return ((y % 4U == 0U) && (y % 100U != 0U)) || (y % 400U == 0U);
}

/* 公历日期 -> 自 2000-01-01 起的天数 */
static uint32_t RTC_DateToDays(uint16_t y, uint8_t m, uint8_t d)
{
    static const uint16_t cum[12] = {0,31,59,90,120,151,181,212,243,273,304,334};
    uint32_t days = 0U;
    uint16_t yy;

    for (yy = 2000U; yy < y; yy++)
    {
        days += RTC_IsLeap(yy) ? 366U : 365U;
    }
    days += cum[m - 1U];
    if ((m > 2U) && RTC_IsLeap(y))
    {
        days++;
    }
    days += (uint32_t)(d - 1U);
    return days;
}

/* 自 2000-01-01 起的天数 -> 公历日期 */
static void RTC_DaysToDate(uint32_t days, uint16_t *y, uint8_t *m, uint8_t *d)
{
    static const uint8_t mdays[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    uint16_t year = 2000U;
    uint8_t  mon  = 1U;
    uint8_t  dim;

    while (1)
    {
        uint16_t ylen = RTC_IsLeap(year) ? 366U : 365U;
        if (days < (uint32_t)ylen)
        {
            break;
        }
        days -= (uint32_t)ylen;
        year++;
    }
    while (1)
    {
        dim = mdays[mon - 1U];
        if ((mon == 2U) && RTC_IsLeap(year))
        {
            dim = 29U;
        }
        if (days < (uint32_t)dim)
        {
            break;
        }
        days -= (uint32_t)dim;
        mon++;
    }
    *y = year;
    *m = mon;
    *d = (uint8_t)(days + 1U);
}

void RTC_Init(void)
{
    static const char *mon_names[12] = {
        "Jan","Feb","Mar","Apr","May","Jun",
        "Jul","Aug","Sep","Oct","Nov","Dec"
    };
    char mon[4] = {0};
    int day = 1, year = 2026;
    int hh = 0, mm = 0, ss = 0;
    uint8_t mi = 0U, i;
    uint32_t epoch;

    /* 备份寄存器里有标记：RTC 已经在走时，保持不动 */
    if (BKP_ReadBackupRegister(RTC_BKP_DR) == RTC_MAGIC)
    {
        return;
    }

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR | RCC_APB1Periph_BKP, ENABLE);
    PWR_BackupAccessCmd(ENABLE);

    /* 复位备份域，确保 RTC 时钟源可重新配置 */
    RCC_BackupResetCmd(ENABLE);
    RCC_BackupResetCmd(DISABLE);

    /* RTC 时钟源：HSE/128 = 62500Hz */
    RCC_RTCCLKConfig(RCC_RTCCLKSource_HSE_Div128);
    RCC_RTCCLKCmd(ENABLE);
    RTC_WaitForSynchro();
    RTC_WaitForLastTask();

    /* 分频 62500 -> 1Hz */
    RTC_SetPrescaler(62500U - 1U);
    RTC_WaitForLastTask();

    /* 解析编译日期/时间："Dec 21 2026" / "17:30:00" */
    if (sscanf(__DATE__, "%3s %d %d", mon, &day, &year) != 3)
    {
        year = 2026; mi = 0U; day = 21;
    }
    else
    {
        for (i = 0U; i < 12U; i++)
        {
            if ((mon[0] == mon_names[i][0]) && (mon[1] == mon_names[i][1]) && (mon[2] == mon_names[i][2]))
            {
                mi = i;
                break;
            }
        }
    }
    (void)sscanf(__TIME__, "%d:%d:%d", &hh, &mm, &ss);

    epoch = RTC_DateToDays((uint16_t)year, (uint8_t)(mi + 1U), (uint8_t)day) * SECONDS_PER_DAY
          + (uint32_t)hh * 3600UL + (uint32_t)mm * 60UL + (uint32_t)ss;

    RTC_SetCounter(epoch);
    RTC_WaitForLastTask();

    BKP_WriteBackupRegister(RTC_BKP_DR, RTC_MAGIC);
}

void RTC_GetDateTime(RTC_DateTime_TypeDef *dt)
{
    uint32_t cnt = RTC_GetCounter();
    uint32_t days = cnt / SECONDS_PER_DAY;
    uint32_t sec  = cnt % SECONDS_PER_DAY;
    uint16_t y;
    uint8_t  m, d;

    RTC_DaysToDate(days, &y, &m, &d);

    dt->year  = y;
    dt->month = m;
    dt->day   = d;
    /* 2000-01-01 是星期六(6)，0=星期日 */
    dt->week  = (uint8_t)((6U + (uint8_t)(days % 7U)) % 7U);
    dt->hour  = (uint8_t)(sec / 3600UL);
    dt->min   = (uint8_t)((sec % 3600UL) / 60UL);
    dt->sec   = (uint8_t)(sec % 60UL);
}