/**
  * @file    task_uart.c
  * @brief   子任务 5：串口周期性发送文本（复用你的 bsp_usart.c）
  */
#include "task_uart.h"
#include "app_common.h"
#include "bsp_usart.h"

void UART_Task(void *arg)
{
    (void)arg;
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   /* 等主任务放行 */

    USART1_SendString("[UART] slave task alive\r\n");

    xTaskNotifyGive(g_mainTask);
    vTaskSuspend(NULL);
}
