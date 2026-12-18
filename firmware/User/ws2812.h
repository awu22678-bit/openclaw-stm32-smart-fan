#ifndef __WS2812_H
#define __WS2812_H
 
// 【关键修改】：去掉了旧的 stm32f10x.h，换成了正点原子的 sys.h (支持HAL库)
#include "./SYSTEM/sys/sys.h"
 
// 【关键修改】：将灯珠数量改为 8，适配您的 WS2812B-8 模块
#define PIXEL_NUM 8
 
#define WS_HIGH 0XF8
#define WS_LOW  0XE0
 
void ws281x_init(void);
void ws281x_closeAll(void);
void ws281x_rainbowCycle(uint8_t wait);
uint32_t ws281x_color(uint8_t red, uint8_t green, uint8_t blue);
void ws281x_setPixelColor(uint16_t n ,uint32_t GRBcolor);
void ws281x_show(void);
 
void ws281x_theaterChase(uint32_t c, uint8_t wait);
void ws281x_colorWipe(uint32_t c, uint8_t wait);
void ws281x_rainbow(uint8_t wait);
void ws281x_theaterChaseRainbow(uint8_t wait);
 
#endif /* __WS2812_H */
