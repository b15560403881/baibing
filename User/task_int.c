/**
  * @file    task_int.c
  * @brief   子任务 3：按键检测子任务
  *          默认 KEY2 接 PA0，内部上拉，按下为低电平；可按原理图修改引脚。
  */
#include "task_int.h"
#include "app_common.h"
#include "stm32f10x.h"
#include "bsp_usart.h"

#define KEY_GPIO_PORT   GPIOA
#define KEY_GPIO_PIN    GPIO_Pin_0
#define KEY_ON          0U

static uint8_t bsp_key_init = 0U;
static uint8_t key_state = 0U;

static void KEY_GPIO_Config(void)
{
    GPIO_InitTypeDef gpio;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    gpio.GPIO_Pin = KEY_GPIO_PIN;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(KEY_GPIO_PORT, &gpio);
}

void INT_Task(void *arg)
{
    uint8_t key_level;

    (void)arg;
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   /* 等主任务放行 */

    if (!bsp_key_init) {
        KEY_GPIO_Config();
        bsp_key_init = 1U;
    }

    key_level = GPIO_ReadInputDataBit(KEY_GPIO_PORT, KEY_GPIO_PIN);
    if (key_level == KEY_ON) {
        if (!key_state) {
            key_state = 1U;
            USART1_SendString("[KEY] pressed\r\n");
        }
    } else {
        key_state = 0U;
    }

    xTaskNotifyGive(g_mainTask);
    vTaskSuspend(NULL);
}
