#ifndef __TASK_DHT11_H
#define __TASK_DHT11_H
/* 子任务 4：DHT11 温湿度读取（复用 bsp_dht11.c），一次约 25ms，演示超时切换 */
void DHT11_Task(void *arg);
#endif
