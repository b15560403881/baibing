/**
 ******************************************************************************
 * @file    main.c
 * @brief   野火指南者 STM32F103 + 3.2寸电阻屏(ILI9341 / XPT2046)
 *          两个界面，触摸任意位置切换：
 *            界面0：姓名「白冰」
 *            界面1：日期时间 + DHT11 温湿度
 *
 * @note    基于野火【标准外设库 STD】例程框架编写，替换到野火
 *          「LCD显示 + 电阻触摸」例程工程的 main.c 即可。
 *          板级驱动（工程自带）：
 *            bsp_lcd.h / bsp_ili9341_lcd  屏
 *            bsp_xpt2046_lcd.h            触摸
 *            bsp_SysTick.h                延时
 *            bsp_dht11.h                  温湿度（PE6，现有工程已带）
 *
 *          中文「张洋」需外部 SPI Flash 中文字库已烧录，否则显示乱码；
 *          数字/英文使用自带 ASCII 字模，不受影响。
 ******************************************************************************
 */

#include "stm32f10x.h"
#include "bsp_lcd.h"
#include "bsp_xpt2046_lcd.h"
#include "bsp_SysTick.h"
#include "bsp_dht11.h"          /* 现有工程已有；若例程无 DHT11 驱动可删除 */
#include <stdio.h>
#include <string.h>

/*=========================== 可修改参数 ===========================*/
#define NAME_STR        "白冰"                 /* 姓名（中文需已烧录字库） */

/* 上电初始日期时间（软件时钟，掉电回到该值） */
#define INIT_YEAR       2026
#define INIT_MONTH      12
#define INIT_DAY        21
#define INIT_HOUR       12
#define INIT_MIN        0
#define INIT_SEC        0
/*=================================================================*/

#define APP_DelayMs(ms)  Delay_ms(ms)          /* 只有 Delay_us 时改 Delay_us((ms)*1000) */

/*------------------------- 软件时钟 -------------------------*/
typedef struct {
    uint16_t year;
    uint8_t  month;
    uint8_t  day;
    uint8_t  hour;
    uint8_t  min;
    uint8_t  sec;
} RTC_TimeTypeDef;

static RTC_TimeTypeDef rtc = {
    INIT_YEAR, INIT_MONTH, INIT_DAY,
    INIT_HOUR, INIT_MIN, INIT_SEC
};

/* 温湿度缓存（DHT11） */
static uint8_t  g_temp  = 0xFF;
static uint8_t  g_humi  = 0xFF;
static uint8_t  g_sensor_ok = 0;

static uint8_t  page = 0;        /* 0=姓名页  1=时间温湿度页 */
static uint8_t  touch_lock = 0;  /* 按下锁，松手后才允许下次切换 */

/*------------------------- 声明 -------------------------*/
static uint8_t  IsLeapYear(uint16_t y);
static uint8_t  MonthDay(uint16_t y, uint8_t m);
static void     Clock_Update(void);
static void     Sensor_Poll(void);
static void     Draw_NamePage(void);
static void     Draw_InfoPage(void);
static void     Refresh_Info(void);
static void     Draw_Page(uint8_t p);


static uint8_t IsLeapYear(uint16_t y)
{
    return ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0)) ? 1 : 0;
}

static uint8_t MonthDay(uint16_t y, uint8_t m)
{
    uint8_t d[] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
    if (m == 2 && IsLeapYear(y)) return 29;
    return d[m - 1];
}

/* 软件时钟走 1 秒并处理进位 */
static void Clock_Update(void)
{
    rtc.sec++;
    if (rtc.sec < 60) return;  rtc.sec = 0;
    rtc.min++;
    if (rtc.min < 60) return;  rtc.min = 0;
    rtc.hour++;
    if (rtc.hour < 24) return; rtc.hour = 0;
    rtc.day++;
    if (rtc.day <= MonthDay(rtc.year, rtc.month)) return;
    rtc.day = 1;
    rtc.month++;
    if (rtc.month <= 12) return;
    rtc.month = 1;
    rtc.year++;
}

/* 读一次 DHT11，更新缓存；失败保留上一次结果并置标志 */
static void Sensor_Poll(void)
{
    DHT11_Data_TypeDef dht;
    if (DHT11_Read(&dht) == DHT11_OK)
    {
        g_temp      = dht.temp_int;
        g_humi      = dht.humi_int;
        g_sensor_ok = 1;
    }
    else
    {
        g_sensor_ok = 0;
    }
}

/* 界面0：姓名 */
static void Draw_NamePage(void)
{
    LCD_SetColors(BLUE, WHITE);
    ILI9341_Clear(0, 0, LCD_X_LENGTH, LCD_Y_LENGTH);

    LCD_SetFont(&Font16x24);
    LCD_SetTextColor(BLUE);
    ILI9341_DispStringLine_EN(LINE(0), "Name Card");

    /* 姓名大字居中 */
    LCD_SetFont(&Font24x32);
    LCD_SetTextColor(BLACK);
    ILI9341_DispString_EN(88, 120, NAME_STR);

    LCD_SetFont(&Font8x16);
    LCD_SetTextColor(GREEN);
    ILI9341_DispStringLine_EN(LINE(9), "Touch screen to switch");
}

/* 界面1：日期时间 + 温湿度 */
static void Draw_InfoPage(void)
{
    char buf[40];

    LCD_SetColors(RED, WHITE);
    ILI9341_Clear(0, 0, LCD_X_LENGTH, LCD_Y_LENGTH);

    LCD_SetFont(&Font16x24);
    LCD_SetTextColor(BLUE);
    ILI9341_DispStringLine_EN(LINE(0), "Time / Sensor");

    /* 日期 */
    LCD_SetTextColor(BLACK);
    sprintf(buf, "%04d-%02d-%02d", rtc.year, rtc.month, rtc.day);
    ILI9341_DispString_EN(20, 70, buf);

    /* 时间 */
    LCD_SetFont(&Font24x32);
    sprintf(buf, "%02d:%02d:%02d", rtc.hour, rtc.min, rtc.sec);
    ILI9341_DispString_EN(20, 110, buf);

    Refresh_Info();

    LCD_SetFont(&Font8x16);
    LCD_SetTextColor(GREEN);
    ILI9341_DispStringLine_EN(LINE(9), "Touch screen to switch");
}

/* 局部刷新温湿度两行（避免整屏闪烁） */
static void Refresh_Info(void)
{
    char buf[40];

    LCD_SetFont(&Font16x24);
    LCD_SetColors(BLACK, WHITE);

    /* 温度行 */
    ILI9341_Clear(20, 170, 200, 26);
    if (g_sensor_ok)
        sprintf(buf, "Temp : %d C", g_temp);
    else
        sprintf(buf, "Temp : -- C");
    ILI9341_DispString_EN(20, 170, buf);

    /* 湿度行 */
    ILI9341_Clear(20, 205, 200, 26);
    if (g_sensor_ok)
        sprintf(buf, "Humi : %d %%", g_humi);
    else
        sprintf(buf, "Humi : -- %%");
    ILI9341_DispString_EN(20, 205, buf);
}

static void Draw_Page(uint8_t p)
{
    if (p == 0) Draw_NamePage();
    else        Draw_InfoPage();
}

int main(void)
{
    uint16_t tick_ms   = 0;
    uint16_t sensor_ms = 0;

    /* 板级初始化（与野火例程一致） */
    SysTick_Init();
    ILI9341_Init();                 /* LCD 初始化，含背光 */
    XPT2046_Init();                /* 触摸引脚初始化 */
    Calibrate_or_Get_TouchParaWithFlash(3, 0);   /* 取触摸校准参数 */
    ILI9341_GramScan(6);           /* 6 模式：文字从左到右正常显示 */

    DHT11_Init();                  /* PE6 温湿度，上电稳定约 1s */
    Sensor_Poll();                 /* 先读一次，避免首页显示 -- */

    Draw_NamePage();                /* 开机显示姓名页 */

    while (1)
    {
        /* 触摸：点击任意处切换，松手后才允许下次翻页 */
        if (XPT2046_TouchDetect() == TOUCH_PRESSED)
        {
            if (!touch_lock)
            {
                touch_lock = 1;
                page ^= 1;
                Draw_Page(page);
            }
        }
        else
        {
            touch_lock = 0;
        }

        APP_DelayMs(10);
        tick_ms   += 10;
        sensor_ms += 10;

        /* 每秒刷新一次时间 */
        if (tick_ms >= 1000)
        {
            tick_ms -= 1000;
            Clock_Update();
            if (page == 1) Refresh_Info();
        }

        /* DHT11 读取间隔 ≥1s，这里每 2s 读一次 */
        if (sensor_ms >= 2000)
        {
            sensor_ms = 0;
            Sensor_Poll();
            if (page == 1) Refresh_Info();
        }
    }
}
