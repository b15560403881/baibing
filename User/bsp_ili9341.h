#ifndef __BSP_ILI9341_H
#define __BSP_ILI9341_H

#include "stm32f10x.h"

/* 野火 3.2 寸 ILI9341 屏：横屏 320x240（0x36=0x40） */
#define LCD_WIDTH       320U
#define LCD_HEIGHT      240U

void ILI9341_Init(void);
void ILI9341_BackLight(uint8_t on);
void ILI9341_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
void ILI9341_WritePixel(uint16_t color);
void ILI9341_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void ILI9341_Clear(uint16_t color);

#endif /* __BSP_ILI9341_H */