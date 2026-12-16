#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* 野火指南者 STM32F103VET6 (Cortex-M3, 72MHz) + Keil MDK(RVDS ARM_CM3 port) */
#include "stm32f10x.h"

/* ---- 调度与时钟 ---- */
#define configUSE_PREEMPTION                    1
#define configUSE_TIME_SLICING                  1
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configCPU_CLOCK_HZ                      ( SystemCoreClock )
#define configTICK_RATE_HZ                      ( 1000UL )   /* 1ms 节拍：10ms = 10 tick */
#define configMAX_PRIORITIES                    ( 5 )
#define configMINIMAL_STACK_SIZE                ( (uint16_t)128 )
#define configTOTAL_HEAP_SIZE                   ( (size_t)( 20 * 1024 ) )
#define configMAX_TASK_NAME_LEN                 ( 16 )
#define configUSE_16_BIT_TICKS                  0
#define configIDLE_SHOULD_YIELD                 1

/* ---- 功能裁剪 ---- */
#define configUSE_MUTEXES                       1
#define configUSE_RECURSIVE_MUTEXES             0
#define configUSE_COUNTING_SEMAPHORES           0
#define configUSE_QUEUE_SETS                    0
#define configUSE_TASK_NOTIFICATIONS            1   /* 子任务“完成”信号直接走任务通知 */
#define configUSE_APPLICATION_TASK_TAG          0
#define configUSE_TRACE_FACILITY                0
#define configUSE_STATS_FORMATTING_FUNCTIONS    0
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configSUPPORT_STATIC_ALLOCATION         0
#define configQUEUE_REGISTRY_SIZE               0
#define configCHECK_FOR_STACK_OVERFLOW          0
#define configUSE_MALLOC_FAILED_HOOK            0
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 0

/* ---- 需要用到的 API（本版本默认关闭，必须显式置 1） ---- */
#define INCLUDE_vTaskDelete         1
#define INCLUDE_vTaskSuspend        1
#define INCLUDE_vTaskDelay          1
#define INCLUDE_xTaskGetHandle      0
#define INCLUDE_xTaskGetCurrentTaskHandle 1
#define INCLUDE_xTaskGetTickCount   1
#define INCLUDE_xTaskGetSchedulerState 0
#define INCLUDE_vTaskPrioritySet    0
#define INCLUDE_uxTaskPriorityGet   0
#define INCLUDE_xTaskResumeFromISR  0

/* ---- Cortex-M3 中断优先级 ----
 * 必须在 main() 里调用 NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4)
 * 逻辑优先级数值越小越紧急；调用 FreeRTOS API 的 ISR 优先级必须 >= 5。
 */
#define configPRIO_BITS                         4
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY         15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY    5
#define configKERNEL_INTERRUPT_PRIORITY \
    ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
    ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )

/* ---- 断言 ---- */
#define configASSERT( x )   if( ( x ) == 0 ) { taskDISABLE_INTERRUPTS(); for( ;; ); }

/* ---- 把内核异常向量映射到 CMSIS 的标准名字 ----
 * 这样 stm32f10x_it.c 中不能再定义 SVC_Handler / PendSV_Handler / SysTick_Handler
 */
#define vPortSVCHandler        SVC_Handler
#define xPortPendSVHandler     PendSV_Handler
#define xPortSysTickHandler    SysTick_Handler

#endif /* FREERTOS_CONFIG_H */
