#include "bsp_hw.h"
#include "./SYSTEM/delay/delay.h"

void DHT11_IO_OUT(void) {
    GPIO_InitTypeDef GPIO_Initure = {0};
    GPIO_Initure.Pin = GPIO_PIN_5;
    GPIO_Initure.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_Initure.Pull = GPIO_PULLUP;
    GPIO_Initure.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_Initure);
}

void DHT11_IO_IN(void) {
    GPIO_InitTypeDef GPIO_Initure = {0};
    GPIO_Initure.Pin = GPIO_PIN_5;
    GPIO_Initure.Mode = GPIO_MODE_INPUT;
    GPIO_Initure.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &GPIO_Initure);
}

void DHT11_Init(void) {
    __HAL_RCC_GPIOA_CLK_ENABLE();
    DHT11_IO_OUT();
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
}

uint8_t DHT11_Read_Bit(void) {
    uint8_t retry = 0;
    while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_5) == GPIO_PIN_SET && retry < 100) { retry++; delay_us(1); }
    retry = 0;
    while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_5) == GPIO_PIN_RESET && retry < 100) { retry++; delay_us(1); }
    delay_us(40);
    if(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_5) == GPIO_PIN_SET) return 1;
    else return 0;
}

uint8_t DHT11_Read_Byte(void) {
    uint8_t i, dat = 0;
    for (i = 0; i < 8; i++) {
        dat <<= 1;
        dat |= DHT11_Read_Bit();
    }
    return dat;
}

uint8_t DHT11_Read_Data(uint8_t *temp, uint8_t *humi) {
    uint8_t buf[5];
    uint8_t i;
    DHT11_IO_OUT();
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
    delay_ms(20); 
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
    delay_us(30); 
    DHT11_IO_IN();
    if(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_5) == GPIO_PIN_RESET) {
        uint8_t retry = 0;
        while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_5) == GPIO_PIN_RESET && retry < 100) { retry++; delay_us(1); }
        retry = 0;
        while(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_5) == GPIO_PIN_SET && retry < 100) { retry++; delay_us(1); }
        for(i = 0; i < 5; i++) buf[i] = DHT11_Read_Byte();
        if((buf[0] + buf[1] + buf[2] + buf[3]) == buf[4]) {
            *humi = buf[0];
            *temp = buf[2];
            return 0; 
        }
    }
    return 1; 
}

void fan_fg_init(void) {
    GPIO_InitTypeDef GPIO_Initure = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_Initure.Pin = GPIO_PIN_1;
    GPIO_Initure.Mode = GPIO_MODE_IT_FALLING; 
    GPIO_Initure.Pull = GPIO_PULLUP;          
    HAL_GPIO_Init(GPIOA, &GPIO_Initure);
    HAL_NVIC_SetPriority(EXTI1_IRQn, 2, 0);   
    HAL_NVIC_EnableIRQ(EXTI1_IRQn);
}

void fan_pwm_init(void) {
    __HAL_RCC_TIM1_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_InitTypeDef gpio_init = {0};
    gpio_init.Pin = GPIO_PIN_8;
    gpio_init.Mode = GPIO_MODE_AF_PP;
    gpio_init.Pull = GPIO_PULLUP;
    gpio_init.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &gpio_init);
    htim1.Instance = TIM1;
    htim1.Init.Prescaler = 0;               
    htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim1.Init.Period = 2880 - 1;           
    htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim1.Init.RepetitionCounter = 0;       
    HAL_TIM_PWM_Init(&htim1);
    TIM_OC_InitTypeDef sConfigOC = {0};
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = 0;                    
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
}

void set_fan_speed(uint8_t speed_percent) {
    if (speed_percent > 100) speed_percent = 100;
    uint16_t compare_value = (2880 * speed_percent) / 100;
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, compare_value); 
}

void buzzer_set(uint8_t state) {
    if (state == 1) {
        __HAL_TIM_SET_PRESCALER(&htim4, 72 - 1);
        __HAL_TIM_SET_AUTORELOAD(&htim4, 500 - 1); 
        __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_3, 250); 
        HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_3);
    } else {
        HAL_TIM_PWM_Stop(&htim4, TIM_CHANNEL_3);
    }
}
