/**
  ******************************************************************
  * @file    main.c
  * @brief   ?? STM32F103 ???:RGB ???????
  *
  * ??«??_??????_2020-05-06.pdf»:
  *   LED_R -> PB5    LED_G -> PB0    LED_B -> PB1
  *   ????:?????,?????
  *
  * ??:??? ? -> ? -> ? ????,????? 500ms,
  *       ????????????
  ******************************************************************
  */

#include "stm32f10x.h"

#define LED_PORT      GPIOB
#define LED_R_PIN     GPIO_Pin_5
#define LED_G_PIN     GPIO_Pin_0
#define LED_B_PIN     GPIO_Pin_1
#define LED_PINS      (LED_R_PIN | LED_G_PIN | LED_B_PIN)

#define LED_BLINK_MS  500       /* ????????(ms),?????????? */

/* ?????????:? -> ? -> ? */
static const uint16_t LedColorPins[3] = { LED_R_PIN, LED_G_PIN, LED_B_PIN };

/* ??????(72MHz ?? 1ms) */
static void Delay_ms(uint32_t ms)
{
    uint32_t i;
    while (ms--) {
        for (i = 0; i < 8000; i++) {
            __NOP();
        }
    }
}

/* ?????,???????(?????) */
static void LED_ShowColor(uint8_t index)
{
    GPIO_SetBits(LED_PORT, LED_PINS);                /* ?? */
    GPIO_ResetBits(LED_PORT, LedColorPins[index]);   /* ????? */
}

int main(void)
{
    GPIO_InitTypeDef gpio;
    uint8_t color_idx = 0;                           /* 0=?,1=?,2=? */

    /* GPIOB ???? */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    /* PB5 / PB0 / PB1 ????,????? = ?? */
    gpio.GPIO_Pin   = LED_PINS;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_PORT, &gpio);
    GPIO_SetBits(LED_PORT, LED_PINS);

    while (1) {
        LED_ShowColor(color_idx);      /* ?????? */
        Delay_ms(LED_BLINK_MS);        /* ?? 500ms */
        color_idx = (color_idx + 1) % 3;
    }
}
