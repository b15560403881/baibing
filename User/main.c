/**
  ******************************************************************
  * @file    main.c
  * @brief   野火 STM32F103 指南者：串口命令控制 LED 和蜂鸣器
  *
  * 引脚：
  *   LED_R -> PB5, LED_G -> PB0, LED_B -> PB1（低电平点亮，共阳）
  *   BEEP  -> PA8（高电平响，三极管驱动）
  *   USART1: PA9(TX) / PA10(RX), 115200 8N1
  *
  * 串口命令（调试助手发送后加回车）：
  *   1 : LED 每 500ms 闪烁（红灯亮/灭交替）
  *   2 : LED 全灭
  *   3 : 蜂鸣器响
  *   4 : 蜂鸣器停
  ******************************************************************
  */

#include "stm32f10x.h"
#include "usart.h"
#include <string.h>

/* ---------- 引脚定义 ---------- */
#define LED_PORT         GPIOB
#define LED_R_PIN        GPIO_Pin_5
#define LED_G_PIN        GPIO_Pin_0
#define LED_B_PIN        GPIO_Pin_1
#define LED_PINS         (LED_R_PIN | LED_G_PIN | LED_B_PIN)

#define BEEP_PORT        GPIOA
#define BEEP_PIN         GPIO_Pin_8

/* ---------- 蜂鸣音参数 ----------
 * TIM2: 72MHz / (71+1) = 1MHz, 每 500us 中断翻转 PA8 => 1kHz 蜂鸣
 */
#define BEEP_TIM_FREQ_HZ  1000u
#define TIM2_PRESCALER    71u
#define TIM2_PERIOD       (1000000u / (2u * BEEP_TIM_FREQ_HZ) - 1u)

/* LED 闪烁间隔 500ms */
#define LED_BLINK_MS     500

/* ---------- 状态变量 ---------- */
static uint8_t  led_blink  = 0;   /* 0=灭, 1=500ms 闪烁 */
static uint8_t  led_state   = 0;   /* 红灯当前是否点亮 */
static uint8_t  beep_on     = 0;   /* 0=停, 1=响 */
static uint16_t tick        = 0;   /* 毫秒计数 */

/* 简单毫秒延时（约 1ms/次，主循环时基） */
static void Delay_ms(uint32_t ms)
{
    uint32_t i;
    while (ms--) {
        for (i = 0; i < 8000; i++) {
            __NOP();
        }
    }
}

/* ---------- 蜂鸣器 TIM2 定时中断初始化 ---------- */
static void BEEP_TIM2_Init(void)
{
    TIM_TimeBaseInitTypeDef tim;
    NVIC_InitTypeDef        nvic;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    tim.TIM_Prescaler         = TIM2_PRESCALER;
    tim.TIM_CounterMode       = TIM_CounterMode_Up;
    tim.TIM_Period            = TIM2_PERIOD;
    tim.TIM_ClockDivision     = TIM_CKD_DIV1;
    tim.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM2, &tim);

    TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);

    nvic.NVIC_IRQChannel                   = TIM2_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 1;
    nvic.NVIC_IRQChannelSubPriority        = 1;
    nvic.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&nvic);

    TIM_Cmd(TIM2, ENABLE);
}

static void Hardware_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA |
                           RCC_APB2Periph_GPIOB, ENABLE);

    /* RGB-LED：推挽输出，初始全灭（高电平熄灭） */
    gpio.GPIO_Pin   = LED_PINS;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_PORT, &gpio);
    GPIO_SetBits(LED_PORT, LED_PINS);

    /* 蜂鸣器 PA8：推挽输出，初始低电平 = 不响 */
    gpio.GPIO_Pin = BEEP_PIN;
    GPIO_Init(BEEP_PORT, &gpio);
    GPIO_ResetBits(BEEP_PORT, BEEP_PIN);

    /* 蜂鸣音时基定时器 */
    BEEP_TIM2_Init();

    /* 串口：USART1 115200，接收中断 + 回显 */
    BSP_USART_Init();
    USART_SendString("STM32 Ready (115200 8N1)\r\n");
    USART_SendString("1:LED blink 500ms  2:LED off  3:Buzzer on  4:Buzzer off\r\n");
}

static void LED_All_Off(void)
{
    GPIO_SetBits(LED_PORT, LED_PINS);
}

static void Beep_On(void)
{
    beep_on = 1;
}

static void Beep_Off(void)
{
    beep_on = 0;
    GPIO_ResetBits(BEEP_PORT, BEEP_PIN);
}

/* 处理串口收到的一行命令 */
static void USART_ProcessCommand(void)
{
    char *cmd = (char *)USART_RxBuffer();

    if (strcmp(cmd, "1") == 0) {
        led_blink = 1;
        led_state = 1;
        tick      = 0;
        GPIO_ResetBits(LED_PORT, LED_R_PIN);   /* 先亮红灯 */
        USART_SendString("1: LED blink 500ms\r\n");
    } else if (strcmp(cmd, "2") == 0) {
        led_blink = 0;
        LED_All_Off();
        USART_SendString("2: LED OFF\r\n");
    } else if (strcmp(cmd, "3") == 0) {
        Beep_On();
        USART_SendString("3: BUZZER ON\r\n");
    } else if (strcmp(cmd, "4") == 0) {
        Beep_Off();
        USART_SendString("4: BUZZER OFF\r\n");
    } else {
        USART_SendString("unknown: ");
        USART_SendString(cmd);
        USART_SendString("\r\n");
    }

    USART_RxClear();
}

int main(void)
{
    Hardware_Init();

    while (1) {
        /* 串口命令 */
        if (USART_RxReady()) {
            USART_ProcessCommand();
        }

        /* LED 闪烁：每 500ms 红灯亮/灭交替 */
        if (led_blink && (++tick >= LED_BLINK_MS)) {
            tick = 0;
            if (led_state) {
                GPIO_SetBits(LED_PORT, LED_R_PIN);   /* 灭 */
                led_state = 0;
            } else {
                GPIO_ResetBits(LED_PORT, LED_R_PIN); /* 亮 */
                led_state = 1;
            }
        }

        Delay_ms(1);
    }
}

/* ===================== 中断服务函数 ===================== */

/* TIM2 更新中断：蜂鸣开启时翻转 PA8，输出 1kHz 蜂鸣音 */
void TIM2_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET) {
        if (beep_on) {
            GPIO_WriteBit(BEEP_PORT, BEEP_PIN,
                          (BitAction)(1 - GPIO_ReadOutputDataBit(BEEP_PORT, BEEP_PIN)));
        }
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    }
}
