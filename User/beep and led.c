/**
  ******************************************************************
  * @file    main.c
  * @brief   ?? STM32F103 ???:?????????? LED ????
  *
  * ??«??_??????_2020-05-06.pdf»:
  *   LED_R -> PB5, LED_G -> PB0, LED_B -> PB1(????,?????)
  *   BEEP  -> PA8(?????,PA8 ??????????)
  *   KEY1  -> PA0, KEY2 -> PC13(?? 4.7K ??,??????)
  *
  * ??:
  *   ??? KEY1:?? LED ? -> ? -> ? ????,??????;
  *   ??? KEY2:??????,???????
  *   ????????,??????
  ******************************************************************
  */

#include "stm32f10x.h"

/* ---------------------- ?????? ---------------------- */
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

/* ---------------------- ???? ---------------------- */
#define LED_BLINK_MS    500u     /* ????????(ms),?????????? */
#define KEY_SCAN_MS     10u      /* ??????(ms) */
#define KEY_DEBOUNCE    2u       /* ?? 2 ???(? 20ms)????????? */

/* ?????????:? -> ? -> ? */
static const uint16_t LedColorPins[3] = { LED_R_PIN, LED_G_PIN, LED_B_PIN };

/* ---------------------- ???? ---------------------- */
static uint8_t  led_on     = 0;   /* LED ?????? */
static uint8_t  beep_on    = 0;   /* ????? */
static uint8_t  color_idx  = 0;   /* 0=?,1=?,2=? */
static uint16_t led_tick   = 0;   /* LED ????,?? ms */
static uint16_t ms_tick    = 0;   /* ??? 1ms ?? */

static uint8_t  key1_last = 1;    /* ?????????? */
static uint8_t  key2_last = 1;
static uint8_t  key1_cnt  = 0;
static uint8_t  key2_cnt  = 0;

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

static void LED_AllOff(void)
{
    GPIO_SetBits(LED_PORT, LED_PINS);
}

/* ???:PA8 ????,???? */
static void BEEP_Set(uint8_t on)
{
    if (on) {
        GPIO_SetBits(BEEP_PORT, BEEP_PIN);
    } else {
        GPIO_ResetBits(BEEP_PORT, BEEP_PIN);
    }
}

/* ????:???? 1,???? 0(????,??????) */
static uint8_t KEY_Pressed(GPIO_TypeDef* port, uint16_t pin)
{
    return (GPIO_ReadInputDataBit(port, pin) == Bit_RESET) ? 1u : 0u;
}

/* 10ms ????:?? + ????????? */
static void KEY_Scan(void)
{
    uint8_t k1 = KEY_Pressed(KEY1_PORT, KEY1_PIN);
    uint8_t k2 = KEY_Pressed(KEY2_PORT, KEY2_PIN);

    /* KEY1:?? LED ?????? */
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
                LED_ShowColor(0);   /* ????????,??? 500ms */
            } else {
                LED_AllOff();
            }
        }
    }

    /* KEY2:????????? */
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

    /* ?? GPIOA / GPIOB / GPIOC ?? */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA |
                           RCC_APB2Periph_GPIOB |
                           RCC_APB2Periph_GPIOC, ENABLE);

    /* PB5 / PB0 / PB1 ????,????? = ?? */
    gpio.GPIO_Pin   = LED_PINS;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_PORT, &gpio);
    LED_AllOff();

    /* PA8 ????,????? = ????? */
    gpio.GPIO_Pin   = BEEP_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_PORT, &gpio);
    BEEP_Set(0);

    /* PA0(KEY1) / PC13(KEY2) ????,?????? 4.7K ???? */
    gpio.GPIO_Pin   = KEY1_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(KEY1_PORT, &gpio);

    gpio.GPIO_Pin   = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &gpio);

    while (1) {
        Delay_ms(1u);
        ms_tick++;

        /* ? 10ms ??????,??? LED ?? */
        if (ms_tick >= KEY_SCAN_MS) {
            ms_tick = 0;
            KEY_Scan();
        }

        /* LED ???? 500ms ?????;??????? */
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
