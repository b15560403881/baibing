/**
  ******************************************************************************
  * @file    stm32f10x_it.c
  * @brief   中断服务函数（FreeRTOS 版）
  *
  * 注意：
  *   1) SVC_Handler / PendSV_Handler / SysTick_Handler 已由 FreeRTOS 内核
  *      （port.c + FreeRTOSConfig.h 中的宏映射）接管，本文件绝不重复定义。
  *   2) USART1_IRQHandler 在 bsp_usart.c 中实现，本文件也不定义。
  ******************************************************************************
  */
#include "stm32f10x_it.h"

/* ---------- Cortex-M3 内核异常：内核未用到的保持空实现 ---------- */
void NMI_Handler(void) {}
void HardFault_Handler(void) { for (;;) {} }
void MemManage_Handler(void) { for (;;) {} }
void BusFault_Handler(void)  { for (;;) {} }
void UsageFault_Handler(void){ for (;;) {} }
void DebugMon_Handler(void)  {}

/* SVC / PendSV / SysTick 由 FreeRTOS 接管，禁止在此定义！ */
