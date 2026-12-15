#include "usart.h"

static char  usart_rx_buf[USART_RX_BUFFER_SIZE];
static uint8_t usart_rx_idx = 0;
static uint8_t usart_rx_ready = 0;

/* USART1: TX=PA9, RX=PA10, 115200 8N1, RX interrupt */
void BSP_USART_Init(void)
{
    GPIO_InitTypeDef gpio;
    USART_InitTypeDef usart;
    NVIC_InitTypeDef nvic;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA |
                           RCC_APB2Periph_USART1 |
                           RCC_APB2Periph_AFIO, ENABLE);

    /* PA9 TX：串口复用推挽输出 */
    gpio.GPIO_Pin   = GPIO_Pin_9;
    gpio.GPIO_Mode  = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &gpio);

    /* PA10 RX */
    gpio.GPIO_Pin  = GPIO_Pin_10;
    gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &gpio);

    usart.USART_BaudRate            = 115200;
    usart.USART_WordLength          = USART_WordLength_8b;
    usart.USART_StopBits            = USART_StopBits_1;
    usart.USART_Parity              = USART_Parity_No;
    usart.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    usart.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART1, &usart);

    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);

    nvic.NVIC_IRQChannel                   = USART1_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 1;
    nvic.NVIC_IRQChannelSubPriority        = 2;
    nvic.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&nvic);

    USART_Cmd(USART1, ENABLE);
}

void USART_SendString(const char *str)
{
    while (*str) {
        while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
        USART_SendData(USART1, (uint16_t)*str++);
    }
}

char *USART_RxBuffer(void)
{
    return usart_rx_buf;
}

uint8_t USART_RxReady(void)
{
    return usart_rx_ready;
}

void USART_RxClear(void)
{
    usart_rx_idx = 0;
    usart_rx_ready = 0;
    usart_rx_buf[0] = '\0';
}

/* Receive one line ended by CR or LF, with echo */
void USART1_IRQHandler(void)
{
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
    {
        uint8_t dat = (uint8_t)USART_ReceiveData(USART1);

        if (!usart_rx_ready) {
            if (dat == '\r' || dat == '\n') {
                if (usart_rx_idx > 0) {
                    usart_rx_buf[usart_rx_idx] = '\0';
                    usart_rx_idx = 0;
                    usart_rx_ready = 1;
                }
            } else {
                if (usart_rx_idx < (USART_RX_BUFFER_SIZE - 1)) {
                    usart_rx_buf[usart_rx_idx++] = (char)dat;
                }
                usart_rx_buf[usart_rx_idx] = '\0';
            }
        }

        /* echo */
        while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
        USART_SendData(USART1, dat);

        USART_ClearITPendingBit(USART1, USART_IT_RXNE);
    }
}

