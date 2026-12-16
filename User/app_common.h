#ifndef __APP_COMMON_H
#define __APP_COMMON_H

#include "FreeRTOS.h"
#include "task.h"
#include "stm32f10x.h"

/* 主任务句柄：各子任务干完活后通知它报告“完成” */
extern TaskHandle_t g_mainTask;

/* 无 printf 依赖的数字发送工具（供各子任务通过串口上报） */
void SendUint(const char *prefix, uint32_t val, const char *suffix);

#endif /* __APP_COMMON_H */
