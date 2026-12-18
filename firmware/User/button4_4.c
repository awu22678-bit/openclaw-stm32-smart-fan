#include "button4_4.h"

// 专为你硬件线序纠偏后的终极矩阵
const uint8_t key_map[4][4] = {
    {16, 12, 8,  4},   // 第一排
    {15, 11, 7,  3},   // 第二排
    {14, 10, 6,  2},   // 第三排
    {13, 9,  5,  1}    // 第四排
};

GPIO_TypeDef* row_ports[4] = {ROW1_PORT, ROW2_PORT, ROW3_PORT, ROW4_PORT};
uint16_t      row_pins[4]  = {ROW1_PIN,  ROW2_PIN,  ROW3_PIN,  ROW4_PIN};
GPIO_TypeDef* col_ports[4] = {COL1_PORT, COL2_PORT, COL3_PORT, COL4_PORT};
uint16_t      col_pins[4]  = {COL1_PIN,  COL2_PIN,  COL3_PIN,  COL4_PIN};

void Button4_4_Init(void) {
    GPIO_InitTypeDef GPIO_Initure = {0};
    uint8_t i;

    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE();
    
    __HAL_RCC_AFIO_CLK_ENABLE();
    __HAL_AFIO_REMAP_SWJ_NOJTAG();

    for (i = 0; i < 4; i++) {
        GPIO_Initure.Pin = row_pins[i];
        GPIO_Initure.Mode = GPIO_MODE_OUTPUT_PP;
        GPIO_Initure.Pull = GPIO_NOPULL;
        GPIO_Initure.Speed = GPIO_SPEED_FREQ_HIGH;
        HAL_GPIO_Init(row_ports[i], &GPIO_Initure);
        HAL_GPIO_WritePin(row_ports[i], row_pins[i], GPIO_PIN_SET);
    }

    for (i = 0; i < 4; i++) {
        GPIO_Initure.Pin = col_pins[i];
        GPIO_Initure.Mode = GPIO_MODE_INPUT;
        GPIO_Initure.Pull = GPIO_PULLUP;
        HAL_GPIO_Init(col_ports[i], &GPIO_Initure);
    }
}

uint8_t Button4_4_Scan(void) {
    static uint8_t key_up = 1; 
    uint8_t row, col, i;

    for (i = 0; i < 4; i++) {
        HAL_GPIO_WritePin(row_ports[i], row_pins[i], GPIO_PIN_RESET);
    }
    delay_us(10); 

    if (HAL_GPIO_ReadPin(col_ports[0], col_pins[0]) == GPIO_PIN_SET &&
        HAL_GPIO_ReadPin(col_ports[1], col_pins[1]) == GPIO_PIN_SET &&
        HAL_GPIO_ReadPin(col_ports[2], col_pins[2]) == GPIO_PIN_SET &&
        HAL_GPIO_ReadPin(col_ports[3], col_pins[3]) == GPIO_PIN_SET) {
        
        key_up = 1; 
        for (i = 0; i < 4; i++) HAL_GPIO_WritePin(row_ports[i], row_pins[i], GPIO_PIN_SET);
        return 0;
    }

    if (key_up == 0) { 
        for (i = 0; i < 4; i++) HAL_GPIO_WritePin(row_ports[i], row_pins[i], GPIO_PIN_SET);
        return 0; 
    }
    delay_ms(10); 
    key_up = 0;   

    for (row = 0; row < 4; row++) {
        for (i = 0; i < 4; i++) HAL_GPIO_WritePin(row_ports[i], row_pins[i], GPIO_PIN_SET);
        HAL_GPIO_WritePin(row_ports[row], row_pins[row], GPIO_PIN_RESET);
        delay_us(20); 

        for (col = 0; col < 4; col++) {
            if (HAL_GPIO_ReadPin(col_ports[col], col_pins[col]) == GPIO_PIN_RESET) {
                for (i = 0; i < 4; i++) HAL_GPIO_WritePin(row_ports[i], row_pins[i], GPIO_PIN_SET);
                return key_map[row][col];
            }
        }
    }
    for (i = 0; i < 4; i++) HAL_GPIO_WritePin(row_ports[i], row_pins[i], GPIO_PIN_SET);
    return 0;
}
