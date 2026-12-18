#ifndef __BUTTON4_4_H
#define __BUTTON4_4_H

#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/delay/delay.h"

// ==================== 跨端口引脚自由映射 ====================
// 行引脚 R1~R4
#define ROW1_PORT   GPIOD
#define ROW1_PIN    GPIO_PIN_6
#define ROW2_PORT   GPIOG
#define ROW2_PIN    GPIO_PIN_9
#define ROW3_PORT   GPIOG
#define ROW3_PIN    GPIO_PIN_11
#define ROW4_PORT   GPIOG
#define ROW4_PIN    GPIO_PIN_13

// 列引脚 C1~C4
#define COL1_PORT   GPIOG
#define COL1_PIN    GPIO_PIN_15
#define COL2_PORT   GPIOB
#define COL2_PIN    GPIO_PIN_4
#define COL3_PORT   GPIOB
#define COL3_PIN    GPIO_PIN_6
#define COL4_PORT   GPIOB
#define COL4_PIN    GPIO_PIN_9

void Button4_4_Init(void);
uint8_t Button4_4_Scan(void);

#endif

