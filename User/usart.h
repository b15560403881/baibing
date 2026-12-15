#ifndef __USART_H
#define __USART_H

#include "stm32f10x.h"

#define USART_RX_BUFFER_SIZE  64

void BSP_USART_Init(void);
void USART_SendString(const char *str);
char *USART_RxBuffer(void);
uint8_t USART_RxReady(void);
void USART_RxClear(void);

#endif /* __USART_H */
