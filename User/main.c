/**
  ******************************************************************************
  * @file    main.c
  * @brief   FreeRTOS：1 个主任务(调度器) + 5 个相互独立的子任务
  *
  * 本文件只负责：硬件初始化 + 主任务调度器。
  * 五个子任务分别放在独立文件：
  *   task_led.c / task_beep.c / task_int.c(按键) / task_dht11.c / task_uart.c
  * 共享对象（主任务句柄、SendUint）在 app_common.c/.h。
  *
  * 调度规则（时间片轮转）
  * --------
  *   主任务 vMainTask 优先级最高，按 红绿灯 -> 蜂鸣器 -> 按键 -> DHT11 -> 串口
  *   顺序轮流给每个子任务分配一个 10ms 时间片：
  *     - 放行子任务（vTaskResume + xTaskNotifyGive），由它占用 CPU；
  *     - 子任务在 10ms 内完成并 xTaskNotifyGive(主任务) 报告 -> 主任务等满
  *       剩余时间后切到下一个，保证每个子任务正好分配到 10ms；
  *     - 超过 10ms 没有报告 -> 判定超时，主任务强制删除并重建该子任务，
  *       然后自动切到下一个任务。
  *
  * 硬件：野火指南者 STM32F103VET6，72MHz
  ******************************************************************************
  */

#include "FreeRTOS.h"
#include "task.h"

#include "stm32f10x.h"
#include "bsp_usart.h"
#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_dht11.h"
#include "app_common.h"

/* 五个子任务的头文件 */
#include "task_led.h"
#include "task_beep.h"
#include "task_int.h"
#include "task_dht11.h"
#include "task_uart.h"

/* ---------------- 可调参数 ---------------- */
#define SLOT_BUDGET_MS      (10U)    /* 每个子任务的时间预算（题目要求的 10ms） */

/* 任务优先级：主任务最高，保证它独占调度权 */
#define MAIN_TASK_PRIO      (4U)
#define SLAVE_TASK_PRIO     (2U)
#define MAIN_STACK_WORDS    (256U)
#define SLAVE_STACK_WORDS   (256U)

/* ---------------- 调度器用的表 ---------------- */
static TaskHandle_t g_slave[5]  = { NULL };
static const char  *g_name[5]   = { "TRAFFIC", "BEEP", "KEY", "DHT11", "UART" };
static uint32_t     g_round     = 0U;

typedef void (*SlaveFunc_t)(void *);
static const SlaveFunc_t g_slaveFunc[5] = {
    LED_Task, BEEP_Task, INT_Task, DHT11_Task, UART_Task
};

/* ---------------- 硬件初始化（调度器启动前，全部裸机完成） ---------------- */
static void Hardware_Init(void)
{
    /* FreeRTOS 要求 Cortex-M3 使用优先级组 4，且全局只设置一次 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    LED_GPIO_Config();          /* PB5/PB0/PB1 推挽输出，默认全灭 */
    LED_All_Off();

    BEEP_Init();                /* PA8 推挽输出，默认静音 */

    USART1_Config();            /* USART1 115200 + 接收中断 */

    DHT11_Init();               /* PE6，内部含上电 1s 稳定延时（发生在调度器启动前） */
}

/* ---------------- 创建一个子任务并立即挂起 ---------------- */
static TaskHandle_t Spawn_Slave(uint8_t index)
{
    TaskHandle_t h = NULL;

    xTaskCreate(g_slaveFunc[index], g_name[index], SLAVE_STACK_WORDS,
                (void *)(uint32_t)index, SLAVE_TASK_PRIO, &h);
    configASSERT(h != NULL);
    vTaskSuspend(h);            /* 创建后先挂起，由主任务点名才运行 */

    return h;
}

/* ---------------- 主任务：调度器 ---------------- */
static void vMainTask(void *arg)
{
    uint8_t i;

    (void)arg;
    USART1_SendString("\r\n=== FreeRTOS 1 main + 5 slaves start ===\r\n");
    SendUint("slot budget = ", SLOT_BUDGET_MS, "ms\r\n");

    for (i = 0U; i < 5U; i++)
    {
        g_slave[i] = Spawn_Slave(i);
    }

    for (;;)
    {
        SendUint("\r\n---- round ", ++g_round, " ----\r\n");

        for (i = 0U; i < 5U; i++)
        {
            TickType_t t_start;
            TickType_t elapsed;
            TickType_t remain;

            t_start = xTaskGetTickCount();      /* 记录本时间片起点 */

            /* 清掉上一轮可能残留的“完成”通知，避免误判 */
            xTaskNotifyStateClear(g_mainTask);

            /* 放行本轮子任务，它占用 CPU 工作 */
            vTaskResume(g_slave[i]);
            xTaskNotifyGive(g_slave[i]);

            /* 最多等 10ms */
            if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(SLOT_BUDGET_MS)) != 0)
            {
                vTaskSuspend(g_slave[i]);   /* 已自我挂起，重复挂起无副作用 */

                USART1_SendString("[SCHED] ");
                USART1_SendString(g_name[i]);
                USART1_SendString(": done, slot 10ms -> next\r\n");

                /* 提前完成也占满自己的 10ms 时间片，五个子任务依次轮流各工作 10ms */
                elapsed = xTaskGetTickCount() - t_start;
                if (elapsed < pdMS_TO_TICKS(SLOT_BUDGET_MS))
                {
                    remain = pdMS_TO_TICKS(SLOT_BUDGET_MS) - elapsed;
                    vTaskDelay(remain);
                }
            }
            else
            {
                /* 超时：强制销毁并重建，防止半途状态污染后续轮次 */
                USART1_SendString("[SCHED] ");
                USART1_SendString(g_name[i]);
                USART1_SendString(": TIMEOUT 10ms -> force switch\r\n");
                vTaskDelete(g_slave[i]);
                g_slave[i] = Spawn_Slave(i);
            }
        }
    }
}

/* ---------------- 入口 ---------------- */
int main(void)
{
    Hardware_Init();

    xTaskCreate(vMainTask, "MAIN", MAIN_STACK_WORDS, NULL, MAIN_TASK_PRIO, &g_mainTask);
    configASSERT(g_mainTask != NULL);

    vTaskStartScheduler();      /* 正常不会返回 */

    for (;;)                    /* 堆空间不足时死在这里 */
    {
    }
}
