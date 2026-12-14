/**
  ******************************************************************
  * @file    main.c
  * @brief   野火 STM32F103 指南者：KEY1 控制 RGB-LED，KEY2 外部中断 + 串口命令控制蜂鸣器
  *
  * 依据《野火_指南者原理图_2020-05-06.pdf》：
  *   KEY1  -> PA0    按下 = 高电平（外部下拉，松开为低）
  *   KEY2  -> PC13   按下 = 高电平（EXTI 外部中断触发）
  *   LED_R -> PB5    LED_G -> PB0  LED_B -> PB1
  *                  低电平点亮，高电平熄灭（共阳）
  *   BEEP  -> PA8    高电平响，低电平停（有源蜂鸣器 + 三极管驱动）
  *
  * 蜂鸣器（中断方式）：
  *   1. KEY2(PC13) 配置为 EXTI13 上升沿外部中断，中断里只置标志，翻转在主循环完成；
  *   2. TIM2 定时中断：蜂鸣开启时在中断服务函数里翻转 PA8 电平，
  *      产生固定频率蜂鸣音；关闭时把 PA8 拉低停止。
  *
  * 串口命令（USART1 115200 8N1，回车发送）：
  *   on  -> 开蜂鸣；off -> 关蜂鸣；led -> 切换 RGB 闪烁；help -> 打印命令列表。
  ******************************************************************
  */

#include "stm32f10x.h"
#include "usart.h"
#include <string.h>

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

/* ---------- 蜂鸣音调参数 ----------
 * 蜂鸣音频率 F = 1000 Hz，则电平翻转周期 = 1/F = 1000us，
 * 半周期（翻转间隔）= 500us。
 * TIM2 时钟 = 72MHz，预分频 72-1 后计数频率 = 1MHz（1us/计数），
 * 自动重装载值 = 500-1，即每 500us 进一次中断翻转电平。
 */
#define BEEP_TIM_FREQ_HZ  1000u
#define TIM2_PRESCALER    71u
#define TIM2_PERIOD       (1000000u / (2u * BEEP_TIM_FREQ_HZ) - 1u)

/* 三色轮流闪烁：每种颜色亮 500ms */
#define LED_BLINK_MS     500
static const uint16_t LedColorPins[3] = { LED_R_PIN, LED_G_PIN, LED_B_PIN };

/* ---------- 状态变量 ---------- */
static uint8_t  beep_on   = 0;   /* 0 = 停，1 = 蜂鸣中 */
static uint8_t  blink_on  = 0;   /* 0 = 不闪，1 = 三色轮流闪烁 */
static uint8_t  color_idx  = 0;   /* 0=红，1=绿，2=蓝 */
static uint16_t tick       = 0;   /* 毫秒计数 */

static volatile uint8_t key2_flag = 0;  /* KEY2 中断置位，主循环清除 */

/* 简单毫秒延时（72MHz 下约 1ms，用于 LED 闪烁时基与按键消抖） */
static void Delay_ms(uint32_t ms)
{
    uint32_t i;
    while (ms--) {
        for (i = 0; i < 8000; i++) {
            __NOP();
        }
    }
}

/* ---------- 蜂鸣器 TIM2 中断初始化 ---------- */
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
    nvic.NVIC_IRQChannelSubPriority       = 1;
    nvic.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&nvic);

    TIM_Cmd(TIM2, ENABLE);
}

/* ---------- KEY2(PC13) 外部中断初始化 ---------- */
static void KEY2_EXTI_Init(void)
{
    GPIO_InitTypeDef  gpio;
    EXTI_InitTypeDef  exti;
    NVIC_InitTypeDef  nvic;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC | RCC_APB2Periph_AFIO, ENABLE);

    /* PC13 浮空输入，按下时读到高电平 */
    gpio.GPIO_Pin   = KEY2_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(KEY2_PORT, &gpio);

    /* 把 PC13 映射到 EXTI13 */
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOC, GPIO_PinSource13);

    exti.EXTI_Line    = EXTI_Line13;
    exti.EXTI_Mode    = EXTI_Mode_Interrupt;
    exti.EXTI_Trigger = EXTI_Trigger_Rising;   /* 按下上升沿触发 */
    exti.EXTI_LineCmd = ENABLE;
    EXTI_Init(&exti);

    nvic.NVIC_IRQChannel                   = EXTI15_10_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 2;
    nvic.NVIC_IRQChannelSubPriority       = 1;
    nvic.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&nvic);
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

    /* 蜂鸣器 PA8：推挽输出，初始低电平 = 不响 */
    gpio.GPIO_Pin = BEEP_PIN;
    GPIO_Init(BEEP_PORT, &gpio);
    GPIO_ResetBits(BEEP_PORT, BEEP_PIN);

    /* KEY1(PA0)：浮空输入，主循环轮询扫描 */
    gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    gpio.GPIO_Pin  = KEY1_PIN;
    GPIO_Init(KEY1_PORT, &gpio);

    /* KEY2(PC13)：外部中断，初始化在 KEY2_EXTI_Init 内完成 */
    KEY2_EXTI_Init();

    /* 蜂鸣音时基定时器 */
    BEEP_TIM2_Init();

    /* 串口：USART1 115200，接收中断 + 回显 */
    BSP_USART_Init();
    USART_SendString("STM32 USART1 Ready (115200 8N1)\r\n");
    USART_SendString("Commands: on / off / led / help\r\n");
}

/* 返回 1 表示检测到一个完整的“按下并松开”动作；按住不重复触发 */
static uint8_t Key1_Pressed(void)
{
    if (GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN) == Bit_SET) {
        Delay_ms(20);                        /* 按下消抖 */
        if (GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN) == Bit_SET) {
            while (GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN) == Bit_SET) {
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

static void Beep_On(void)
{
    beep_on = 1;
}

static void Beep_Off(void)
{
    beep_on = 0;
    GPIO_ResetBits(BEEP_PORT, BEEP_PIN);               /* 停止时拉低 */
}

/* 处理串口收到的一行命令 */
static void USART_ProcessCommand(void)
{
    char *cmd = (char *)USART_RxBuffer();

    if (strcmp(cmd, "on") == 0) {
        Beep_On();
        USART_SendString("beep: ON\r\n");
    } else if (strcmp(cmd, "off") == 0) {
        Beep_Off();
        USART_SendString("beep: OFF\r\n");
    } else if (strcmp(cmd, "led") == 0) {
        blink_on = !blink_on;
        if (blink_on) {
            color_idx = 0;
            tick = 0;
            LED_ShowColor(color_idx);
            USART_SendString("led: BLINK\r\n");
        } else {
            GPIO_SetBits(LED_PORT, LED_PINS);
            USART_SendString("led: OFF\r\n");
        }
    } else if (strcmp(cmd, "help") == 0) {
        USART_SendString("on  - beep ON\r\n");
        USART_SendString("off - beep OFF\r\n");
        USART_SendString("led - toggle RGB blink\r\n");
    } else {
        USART_SendString("unknown command: ");
        USART_SendString(cmd);
        USART_SendString("\r\n");
    }

    USART_RxClear();
}

int main(void)
{
    Hardware_Init();

    while (1) {
        /* KEY1：三色轮流闪烁 开/关 */
        if (Key1_Pressed()) {
            blink_on = !blink_on;
            if (blink_on) {
                color_idx = 0;
                tick = 0;
                LED_ShowColor(color_idx);
            } else {
                GPIO_SetBits(LED_PORT, LED_PINS);
            }
        }

        /* KEY2 中断标志：主循环消抖后翻转蜂鸣 */
        if (key2_flag) {
            Delay_ms(20);
            if (GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN) == Bit_SET) {
                if (beep_on) {
                    Beep_Off();
                } else {
                    Beep_On();
                }
            }
            key2_flag = 0;
        }

        /* 串口命令处理 */
        if (USART_RxReady()) {
            USART_ProcessCommand();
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

/* ===================== 中断服务函数 ===================== */

/* KEY2(PC13) 外部中断：只置标志，具体翻转在主循环完成 */
void EXTI15_10_IRQHandler(void)
{
    if (EXTI_GetITStatus(EXTI_Line13) != RESET) {
        key2_flag = 1;
        EXTI_ClearITPendingBit(EXTI_Line13);
    }
}

/* TIM2 更新中断：蜂鸣开启时翻转 PA8 电平，输出蜂鸣音 */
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
