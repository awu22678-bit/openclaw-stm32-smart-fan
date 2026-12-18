#ifndef __BSP_HW_H
#define __BSP_HW_H

#include "./SYSTEM/sys/sys.h"

extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim4;

/* DHT11 传感器 */
void DHT11_Init(void);
uint8_t DHT11_Read_Data(uint8_t *temp, uint8_t *humi);

/* 风扇与蜂鸣器 */
void fan_fg_init(void);
void fan_pwm_init(void);
void set_fan_speed(uint8_t speed_percent);
void buzzer_set(uint8_t state);

#endif
