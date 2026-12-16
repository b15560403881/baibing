/**
  * @file    app_common.c
  * @brief   各子任务共享的全局对象与工具函数
  */
#include "app_common.h"
#include "bsp_usart.h"

/* 主任务句柄，由 main.c 创建主任务时赋值；子任务完成后通知它 */
TaskHandle_t g_mainTask = NULL;

/**
  * @brief  用串口发送一个无符号整数（10 进制，不依赖 printf）
  */
void SendUint(const char *prefix, uint32_t val, const char *suffix)
{
    char    digits[11];
    uint8_t n = 0U;

    if (val == 0U)
    {
        digits[n++] = '0';
    }
    while (val != 0U)
    {
        digits[n++] = (char)('0' + (val % 10U));
        val /= 10U;
    }

    USART1_SendString(prefix);
    while (n != 0U)
    {
        USART1_SendChar(digits[--n]);
    }
    USART1_SendString(suffix);
}
