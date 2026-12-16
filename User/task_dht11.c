/**
  * @file    task_dht11.c
  * @brief   子任务 4：DHT11 温湿度读取（复用你的 bsp_dht11.c）
  */
#include "task_dht11.h"
#include "app_common.h"
#include "bsp_usart.h"
#include "bsp_dht11.h"

void DHT11_Task(void *arg)
{
    static DHT11_Data_TypeDef dht;   /* 本文件私有测量数据 */

    (void)arg;
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   /* 等主任务放行 */

    /*
     * 一次完整 DHT11 读取约需 20ms(起始信号)+若干 ms(数据) ≈ 25ms，
     * 大于 10ms 预算 —— 因此本任务会被主任务判定超时并强制切换，
     * 这正是“规定时间内未完成自动切换下一个任务”的演示重点。
     * 若想让它读到数据，把 main.c 里的 SLOT_BUDGET_MS 调到 30 再编译即可。
     */
    if (DHT11_Read(&dht) == DHT11_OK)
    {
        USART1_SendString("[DHT11] OK, T=");
        SendUint("", (uint32_t)dht.temp_int, "C  RH=");
        SendUint("", (uint32_t)dht.humi_int, "%\r\n");
    }

    xTaskNotifyGive(g_mainTask);
    vTaskSuspend(NULL);
}
