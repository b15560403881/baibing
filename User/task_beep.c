/**
  * @file    task_beep.c
  * @brief   子任务 2：蜂鸣器开/关翻转（复用你的 bsp_beep.c）
  */
#include "task_beep.h"
#include "app_common.h"
#include "bsp_beep.h"

void BEEP_Task(void *arg)
{
    static uint8_t beep_state = 0U;

    (void)arg;
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   /* 等主任务放行 */

    beep_state ^= 1U;
    if (beep_state)
    {
        BEEP_ON();
    }
    else
    {
        BEEP_OFF();
    }

    xTaskNotifyGive(g_mainTask);
    vTaskSuspend(NULL);
}
