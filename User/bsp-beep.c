#include "bsp_beep.h"
#include "delay.h"

void BEEP_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_RCC_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    BEEP_Off();
}

void BEEP_On(void)
{
    GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN);
}

void BEEP_Off(void)
{
    GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN);
}

/* ????? on_ms ?? */
void BEEP_Beep(uint32_t on_ms)
{
    BEEP_On();
    delay_ms((uint16_t)on_ms);
    BEEP_Off();
}

/*
 * ????:
 *   ?? 120ms - ? 120ms - ?? 120ms - ? 120ms - ?? 600ms - ? 800ms
 * ????????
 */
void BEEP_TwoShortOneLong(void)
{
    BEEP_Beep(BEEP_SHORT_MS);
    delay_ms(BEEP_GAP_MS);

    BEEP_Beep(BEEP_SHORT_MS);
    delay_ms(BEEP_GAP_MS);

    BEEP_Beep(BEEP_LONG_MS);
    delay_ms(BEEP_LOOP_MS);
}
