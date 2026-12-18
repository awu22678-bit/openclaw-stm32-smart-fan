#ifndef __APP_LOGIC_H
#define __APP_LOGIC_H

#include "./SYSTEM/sys/sys.h"
#include "ws2812.h"

// 声明全局变量，实际定义在 main.c 中
extern uint8_t hour, minute, second;
extern volatile uint8_t sys_mode, set_cursor, blink_flag;
extern volatile uint8_t cd_active, cd_hour, cd_minute, cd_second, cd_cursor;
extern volatile uint32_t cd_total_sec;
extern volatile uint8_t fan_mode;
extern volatile uint16_t fan_rpm;
extern uint8_t current_temp, current_humi;
extern volatile uint8_t debug_key;
extern uint8_t beep_active;

extern const uint8_t PigBmp[512];

/* 应用逻辑函数接口 */
void show_single_led(uint8_t led_index, uint32_t color);
void time_add(void);
void time_sub(void);
void cd_time_add(void);
void cd_time_sub(void);
void time_carry(void);
void fan_core_controller(uint8_t temp, uint8_t humi);
void update_oled_time(void);

#endif
