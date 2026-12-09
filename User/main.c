/**
  ******************************************************************
  * @file    main.c
  * @brief   野火 STM32F103 指南者：KEY1 控制 RGB-LED，KEY2 控制蜂鸣器
  *
  * 依据《野火_指南者原理图_2020-05-06.pdf》：
  *   KEY1  -> PA0    按下 = 高电平（外部下拉，松开为低）
  *   KEY2  -> PC13   按下 = 高电平
  *   LED_R -> PB5    LED_G -> PB0  LED_B -> PB1
  *                  低电平点亮，高电平熄灭（共阳）
  *   BEEP  -> PA8    高电平响，低电平停（有源蜂鸣器 + 三极管驱动）
  *
  * 功能：按一下 KEY1，RGB 三色灯红→绿→蓝轮流闪烁；再按一次全部熄灭。
  *       按一下 KEY2，蜂鸣器响/停翻转（响起来就一直响，再按一次才停）。
  *       按住按键不会连续触发。
  ******************************************************************
  */

#include "stm32f10x.h"

/* ---------- 引脚定义 ---------- */
#define KEY1_PORT        GPIOA
#define KEY1_PIN         GPIO_Pin_0
#define KEY2_PORT        GPIOC
#define KEY2_PIN         GPIO_Pin_13

#define LED_PORT         GPIOB
#define LED_R_PIN        GPIO_Pin_5
#define LED_G_PIN        GPIO_Pin_0
#define LED_B_PIN        GPIO_Pin_1
#define LED_PINS         (LED_R_PIN | LED_G_PIN | LED_B_PIN)

#define BEEP_PORT        GPIOA
#define BEEP_PIN         GPIO_Pin_8

#define LED_ON           0     /* 低电平点亮 */
#define LED_OFF          1     /* 高电平熄灭 */
#define BEEP_ON          1     /* 高电平响 */
#define BEEP_OFF         0     /* 低电平停 */

/* 三色轮流闪烁：每种颜色亮 500ms，顺序 红 -> 绿 -> 蓝 -> 红 ... */
#define LED_BLINK_MS     500
static const uint16_t LedColorPins[3] = { LED_R_PIN, LED_G_PIN, LED_B_PIN };

/* 简单毫秒延时（72MHz 下约 1ms，用于按键消抖和闪烁时基） */
static void Delay_ms(uint32_t ms)
{
    uint32_t i;
    while (ms--) {
        for (i = 0; i < 8000; i++) {
            __NOP();
        }
    }
}

static void Hardware_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA |
                           RCC_APB2Periph_GPIOB |
                           RCC_APB2Periph_GPIOC, ENABLE);

    /* RGB-LED：推挽输出，初始高电平 = 全灭 */
    gpio.GPIO_Pin   = LED_PINS;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_PORT, &gpio);
    GPIO_SetBits(LED_PORT, LED_PINS);

    /* 蜂鸣器：推挽输出，初始低电平 = 不响 */
    gpio.GPIO_Pin = BEEP_PIN;
    GPIO_Init(BEEP_PORT, &gpio);
    GPIO_ResetBits(BEEP_PORT, BEEP_PIN);

    /* 按键：外部已有下拉电阻，浮空输入；按下时读到高电平 */
    gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    gpio.GPIO_Pin  = KEY1_PIN;
    GPIO_Init(KEY1_PORT, &gpio);
    gpio.GPIO_Pin  = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &gpio);
}

/* 返回 1 表示检测到一个完整的“按下并松开”动作；按住不重复触发 */
static uint8_t Key_Pressed(GPIO_TypeDef* port, uint16_t pin)
{
    if (GPIO_ReadInputDataBit(port, pin) == Bit_SET) {
        Delay_ms(20);                        /* 按下消抖 */
        if (GPIO_ReadInputDataBit(port, pin) == Bit_SET) {
            while (GPIO_ReadInputDataBit(port, pin) == Bit_SET) {
                /* 等待按键松开，避免长按连续翻转 */
            }
            Delay_ms(20);                    /* 松开消抖 */
            return 1;
        }
    }
    return 0;
}

/* 先全灭，再点亮指定颜色（0=红，1=绿，2=蓝；低电平点亮） */
static void LED_ShowColor(uint8_t index)
{
    GPIO_SetBits(LED_PORT, LED_PINS);                 /* 全灭 */
    GPIO_ResetBits(LED_PORT, LedColorPins[index]);    /* 当前颜色亮 */
}

int main(void)
{
    uint8_t blink_on  = 0;                   /* 0 = 不闪，1 = 三色轮流闪烁 */
    uint8_t color_idx = 0;                   /* 0=红，1=绿，2=蓝 */
    uint16_t tick     = 0;                   /* 毫秒计数 */
    uint8_t beep_on   = 0;                   /* 0 = 停，1 = 响 */

    Hardware_Init();

    while (1) {
        /* KEY1：三色轮流闪烁 开/关 */
        if (Key_Pressed(KEY1_PORT, KEY1_PIN)) {
            blink_on = !blink_on;
            if (blink_on) {
                color_idx = 0;
                tick = 0;
                LED_ShowColor(color_idx);             /* 立即亮红灯 */
            } else {
                GPIO_SetBits(LED_PORT, LED_PINS);     /* 全部熄灭 */
            }
        }

        /* KEY2：蜂鸣器开关（按一次开始一直响，再按一次停） */
        if (Key_Pressed(KEY2_PORT, KEY2_PIN)) {
            beep_on = !beep_on;
            if (beep_on) {
                GPIO_SetBits(BEEP_PORT, BEEP_PIN);    /* 高电平响 */
            } else {
                GPIO_ResetBits(BEEP_PORT, BEEP_PIN);  /* 低电平停 */
            }
        }

        /* 每 500ms 切换到下一种颜色：红 -> 绿 -> 蓝 -> 红 ... */
        if (blink_on && (++tick >= LED_BLINK_MS)) {
            tick = 0;
            color_idx = (color_idx + 1) % 3;
            LED_ShowColor(color_idx);
        }

        Delay_ms(1);                                  /* 1ms 时基 */
    }
}
