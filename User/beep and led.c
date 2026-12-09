/**
  ******************************************************************
  * @file    main.c
  * @brief   野火 STM32F103 指南者：两个开关分别控制三色 LED 和蜂鸣器
  *
  * 依据《野火_指南者原理图_2020-05-06.pdf》：
  *   LED_R -> PB5, LED_G -> PB0, LED_B -> PB1（共阳驱动，低电平点亮）
  *   BEEP  -> PA8（三极管驱动，PA8 输出高电平时蜂鸣器响）
  *   KEY1  -> PA0, KEY2 -> PC13（按下接 3.3V，即高电平有效）
  *
  * 功能：
  *   按一下 KEY1：三色 LED 红 -> 绿 -> 蓝 交替闪烁，再按一下熄灭；
  *   按一下 KEY2：蜂鸣器持续响，再按一下停止。
  *   两个开关互不影响，可同时开启。
  ******************************************************************
  */

#include "stm32f10x.h"

/* ---------------------- 硬件引脚定义 ---------------------- */
#define LED_PORT        GPIOB
#define LED_R_PIN       GPIO_Pin_5
#define LED_G_PIN       GPIO_Pin_0
#define LED_B_PIN       GPIO_Pin_1
#define LED_PINS        (LED_R_PIN | LED_G_PIN | LED_B_PIN)

#define BEEP_PORT       GPIOA
#define BEEP_PIN        GPIO_Pin_8

#define KEY1_PORT       GPIOA
#define KEY1_PIN        GPIO_Pin_0
#define KEY2_PORT       GPIOC
#define KEY2_PIN        GPIO_Pin_13

/* ---------------------- 参数配置 ---------------------- */
#define LED_BLINK_MS    500u     /* 每种颜色点亮时间(ms)，改这个值调整闪烁速度 */
#define KEY_SCAN_MS     10u      /* 按键扫描周期(ms) */
#define KEY_DEBOUNCE    2u       /* 连续 2 次扫描(约 20ms)状态一致才确认按键 */

/* 轮流点亮的引脚顺序：红 -> 绿 -> 蓝 */
static const uint16_t LedColorPins[3] = { LED_R_PIN, LED_G_PIN, LED_B_PIN };

/* ---------------------- 状态变量 ---------------------- */
static uint8_t  led_on     = 0;   /* LED 三色闪烁开关 */
static uint8_t  beep_on    = 0;   /* 蜂鸣器开关 */
static uint8_t  color_idx  = 0;   /* 0=红，1=绿，2=蓝 */
static uint16_t led_tick   = 0;   /* LED 换色计时，单位 ms */
static uint16_t ms_tick    = 0;   /* 主循环 1ms 节拍 */

static uint8_t  key1_last = 0;    /* 按键未按下时为低电平 */
static uint8_t  key2_last = 0;
static uint8_t  key1_cnt  = 0;
static uint8_t  key2_cnt  = 0;

/* 简单毫秒延时（72MHz 下约 1ms） */
static void Delay_ms(uint32_t ms)
{
    uint32_t i;
    while (ms--) {
        for (i = 0; i < 8000; i++) {
            __NOP();
        }
    }
}

/* 先全部熄灭，再点亮指定颜色（低电平点亮） */
static void LED_ShowColor(uint8_t index)
{
    GPIO_SetBits(LED_PORT, LED_PINS);                /* 全灭 */
    GPIO_ResetBits(LED_PORT, LedColorPins[index]);   /* 当前颜色亮 */
}

static void LED_AllOff(void)
{
    GPIO_SetBits(LED_PORT, LED_PINS);
}

/* 蜂鸣器：PA8 高电平响，低电平停 */
static void BEEP_Set(uint8_t on)
{
    if (on) {
        GPIO_SetBits(BEEP_PORT, BEEP_PIN);
    } else {
        GPIO_ResetBits(BEEP_PORT, BEEP_PIN);
    }
}

/* 读取按键：按下返回 1，松开返回 0（指南者按键按下接 3.3V，高电平有效） */
static uint8_t KEY_Pressed(GPIO_TypeDef* port, uint16_t pin)
{
    return (GPIO_ReadInputDataBit(port, pin) == Bit_SET) ? 1u : 0u;
}

/* 10ms 调用一次：消抖 + 按下沿翻转对应开关 */
static void KEY_Scan(void)
{
    uint8_t k1 = KEY_Pressed(KEY1_PORT, KEY1_PIN);
    uint8_t k2 = KEY_Pressed(KEY2_PORT, KEY2_PIN);

    /* KEY1：切换 LED 三色交替闪烁 */
    if (k1 != key1_last) {
        key1_last = k1;
        key1_cnt = 0;
    } else if (key1_cnt < KEY_DEBOUNCE + 1u) {
        key1_cnt++;
        if (key1_cnt == KEY_DEBOUNCE && k1 == 1u) {
            led_on = (uint8_t)!led_on;
            color_idx = 0;
            led_tick = 0;
            if (led_on) {
                LED_ShowColor(0);   /* 开启后立即亮红灯，不用等 500ms */
            } else {
                LED_AllOff();
            }
        }
    }

    /* KEY2：切换蜂鸣器持续鸣响 */
    if (k2 != key2_last) {
        key2_last = k2;
        key2_cnt = 0;
    } else if (key2_cnt < KEY_DEBOUNCE + 1u) {
        key2_cnt++;
        if (key2_cnt == KEY_DEBOUNCE && k2 == 1u) {
            beep_on = (uint8_t)!beep_on;
            BEEP_Set(beep_on);
        }
    }
}

int main(void)
{
    GPIO_InitTypeDef gpio;

    /* 使能 GPIOA / GPIOB / GPIOC 时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA |
                           RCC_APB2Periph_GPIOB |
                           RCC_APB2Periph_GPIOC, ENABLE);

    /* PB5 / PB0 / PB1 推挽输出，初始高电平 = 全灭 */
    gpio.GPIO_Pin   = LED_PINS;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_PORT, &gpio);
    LED_AllOff();

    /* PA8 推挽输出，初始低电平 = 蜂鸣器不响 */
    gpio.GPIO_Pin   = BEEP_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_PORT, &gpio);
    BEEP_Set(0);

    /* PA0(KEY1) / PC13(KEY2) 浮空输入，按下时接 3.3V（高电平有效） */
    gpio.GPIO_Pin   = KEY1_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(KEY1_PORT, &gpio);

    gpio.GPIO_Pin   = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &gpio);

    while (1) {
        Delay_ms(1u);
        ms_tick++;

        /* 每 10ms 扫描一次按键，不阻塞 LED 换色 */
        if (ms_tick >= KEY_SCAN_MS) {
            ms_tick = 0;
            KEY_Scan();
        }

        /* LED 开启时每 500ms 换一种颜色；关闭时保持全灭 */
        if (led_on) {
            led_tick++;
            if (led_tick >= LED_BLINK_MS) {
                led_tick = 0;
                color_idx = (color_idx + 1u) % 3u;
                LED_ShowColor(color_idx);
            }
        }
    }
}
