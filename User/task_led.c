/**
  * @file    task_led.c
  * @brief   子任务 1：RGB LED 三色轮流点亮（复用你的 bsp_led.c）
  */
#include "task_led.h"
#include "app_common.h"
#include "bsp_led.h"

void LED_Task(void *arg)
{
    static uint8_t color = 0U;

    (void)arg;
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   /* 等主任务放行 */

    LED_All_Off();
    switch (color++ % 3U)
    {
        case 0U: LED_R_On(); break;
        case 1U: LED_G_On(); break;
        default: LED_B_On(); break;
    }

    xTaskNotifyGive(g_mainTask);   /* 几微秒即可完成，远小于 10ms */
    vTaskSuspend(NULL);            /* 干完活就地挂起，等下一轮 */
}
