/**
 ****************************************************************************************************
 * @file        main.c
 * @author      正点原子团队 / 优化：终极智能风扇系统 (IoT版)
 * @version     V7.0 (终极重构版：纯净三层架构分离，蓝牙与16键完美融合)
 ****************************************************************************************************
 */

#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/usart/usart.h"
#include "./SYSTEM/delay/delay.h"
#include "./BSP/LED/led.h"
#include "./BSP/OLED/oled.h"
#include "ws2812.h"
#include <string.h>
#include <stdio.h> 
#include "button4_4.h" 
#include "./BSP/atk_ble03.h"

// 引入我们刚才拆分出来的两个核心组件
#include "bsp_hw.h"
#include "app_logic.h"

extern uint16_t g_usart_rx_sta;
extern uint8_t  g_usart_rx_buf[];

TIM_HandleTypeDef htim1; 
TIM_HandleTypeDef htim2; 
TIM_HandleTypeDef htim3; 
TIM_HandleTypeDef htim4; 

// ================== 全局变量实际定义区 ==================
volatile uint8_t tim2_seconds = 0;   
uint8_t  hour   = 23;
uint8_t  minute = 59;
uint8_t  second = 55;

volatile uint8_t  sys_mode = 0;       
volatile uint8_t  set_cursor = 0;     
volatile uint16_t idle_tick = 0;      
volatile uint8_t  blink_flag = 0;     
volatile uint16_t blink_tick = 0;     
uint8_t beep_active = 0;       

volatile uint8_t  cd_active = 0;      
volatile uint32_t cd_total_sec = 0;   
volatile uint8_t  cd_hour = 0;        
volatile uint8_t  cd_minute = 0;      
volatile uint8_t  cd_second = 0;      
volatile uint8_t  cd_cursor = 0;      

volatile uint8_t  fan_mode = 0;        
volatile uint32_t fan_pulse_count = 0; 
volatile uint16_t fan_rpm = 0;         
uint8_t current_temp = 0;              
uint8_t current_humi = 0;              
volatile uint8_t debug_key = 0;
// =======================================================


void MX_TIM2_Init(void) {
    __HAL_RCC_TIM2_CLK_ENABLE();
    htim2.Instance = TIM2;
    htim2.Init.Prescaler = 7200 - 1;       
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim2.Init.Period = 10000 - 1;         
    htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    HAL_TIM_Base_Init(&htim2);
    HAL_TIM_Base_Start_IT(&htim2);
}

void MX_TIM3_Init(void) {
    __HAL_RCC_TIM3_CLK_ENABLE();
    htim3.Instance = TIM3;
    htim3.Init.Prescaler = 7200 - 1;       
    htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim3.Init.Period = 100 - 1;           
    htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    HAL_TIM_Base_Init(&htim3);
    HAL_TIM_Base_Start_IT(&htim3);
}

void MX_TIM4_PWM_Init(void) {
    __HAL_RCC_TIM4_CLK_ENABLE();
    htim4.Instance = TIM4;
    htim4.Init.Prescaler = 0;               
    htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim4.Init.Period = 65535;             
    htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    HAL_TIM_PWM_Init(&htim4);
    TIM_OC_InitTypeDef sConfigOC = {0};
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = 0;                    
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    HAL_TIM_PWM_ConfigChannel(&htim4, &sConfigOC, TIM_CHANNEL_3);
}

void HAL_TIM_PWM_MspInit(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM4) {
        __HAL_RCC_GPIOB_CLK_ENABLE();          
        GPIO_InitTypeDef gpio_init = {0};
        gpio_init.Pin = GPIO_PIN_8;
        gpio_init.Mode = GPIO_MODE_AF_PP;      
        gpio_init.Pull = GPIO_PULLUP;          
        gpio_init.Speed = GPIO_SPEED_FREQ_HIGH;
        HAL_GPIO_Init(GPIOB, &gpio_init);      
    }
}

void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM2) {
        HAL_NVIC_SetPriority(TIM2_IRQn, 0, 0);
        HAL_NVIC_EnableIRQ(TIM2_IRQn);
    }
    else if (htim->Instance == TIM3) {
        HAL_NVIC_SetPriority(TIM3_IRQn, 1, 0);
        HAL_NVIC_EnableIRQ(TIM3_IRQn);
    }
}

void beep_init(void) {
    MX_TIM4_PWM_Init();   
    MX_TIM3_Init();       
}

void EXTI1_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_1); }
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) { if (GPIO_Pin == GPIO_PIN_1) fan_pulse_count++; }

void TIM2_IRQHandler(void) { HAL_TIM_IRQHandler(&htim2); }
void TIM3_IRQHandler(void) { HAL_TIM_IRQHandler(&htim3); }

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM2) {
        tim2_seconds++;
        fan_rpm = fan_pulse_count * 30; 
        fan_pulse_count = 0; 
    }
    else if (htim->Instance == TIM3) {
        if (sys_mode == 1 || sys_mode == 2) {
            idle_tick++;
            if (idle_tick >= 500) {   
                sys_mode = 0;         
                idle_tick = 0;
            }
            blink_tick++;
            if (blink_tick >= 50) {   
                blink_flag = !blink_flag; 
                blink_tick = 0;
            }
        }
    }
}

int main(void)
{
    HAL_Init();
    sys_stm32_clock_init(RCC_PLL_MUL9);
    delay_init(72);
    usart_init(115200); 
    led_init();
    oled_init();
    beep_init();  
    ws281x_init();
    
    Button4_4_Init(); 
    fan_pwm_init();
    fan_fg_init();    
    DHT11_Init();      

    DHT11_Read_Data(&current_temp, &current_humi);
    fan_core_controller(current_temp, current_humi);

    atk_ble03_init(115200);       
    ATK_BLE03_LDO(1);             
    atk_ble03_uart_rx_restart();  

    show_single_led(1, ws281x_color(0, 25, 25)); 
    update_oled_time();
    MX_TIM2_Init();

    uint8_t last_sec = tim2_seconds;
    uint8_t last_sys_mode = 0;   
    uint8_t last_blink = 0;      

    while (1)
    {
        uint8_t key = Button4_4_Scan();
        
        if (key != 0) {
            buzzer_set(1); delay_ms(50); buzzer_set(0); 
            debug_key = key; 
            
            // ================= 【核心按键状态机】 =================
            if (sys_mode == 0) { 
                if (key == 1)      fan_mode = 1; 
                else if (key == 2) fan_mode = 2; 
                else if (key == 3) fan_mode = 3; 
                else if (key == 4) fan_mode = 0; 
                else if (key == 12){             
                    fan_mode = (fan_mode == 4) ? 0 : 4; 
                }
                else if (key == 6) { 
                    sys_mode = 1;     
                    set_cursor = 0;
                    show_single_led(3, ws281x_color(25, 15, 0)); 
                }
                else if (key == 8) { 
                    sys_mode = 2;  
                    cd_cursor = 0; 
                    show_single_led(3, ws281x_color(25, 0, 25)); 
                }
                
                if (sys_mode == 0) fan_core_controller(current_temp, current_humi);
            } 
            else if (sys_mode == 1) { 
                if (key == 6)      set_cursor = (set_cursor + 1) % 3; 
                else if (key == 5) time_add();                        
                else if (key == 7) time_sub();                        
                else if (key == 8 || key == 4) sys_mode = 0;          
            }
            else if (sys_mode == 2) { 
                if (key == 6) {
                    cd_cursor = (cd_cursor + 1) % 3; 
                }
                else if (key == 5) cd_time_add();    
                else if (key == 7) cd_time_sub();    
                else if (key == 8) {                 
                    cd_total_sec = (cd_hour * 3600) + (cd_minute * 60) + cd_second;
                    if (cd_total_sec > 0) {
                        cd_active = 1; 
                    }
                    sys_mode = 0; 
                }
            }
            // =======================================================
            
            idle_tick = 0;    
            blink_flag = 0;   
            blink_tick = 0;
            update_oled_time(); 
        }

        // ================= 【处理来自蓝牙的控制指令】 =================
        if (atk_ble03_get_conn_sta() == ATK_BLE03_CONNECTED) {
            uint8_t *ble_recv_dat = atk_ble03_uart_rx_get_frame(); // 获取蓝牙透传过来的数据
            if (ble_recv_dat != NULL) {
                uint8_t cmd = ble_recv_dat[0]; // 提取指令字符

                if (sys_mode == 0) { 
                    uint8_t mode_changed = 0;
                    
                    // 【核心修复】：这里的字符指令已与你的物理键盘逻辑完美对齐！
                    if (cmd == '1')      { fan_mode = 1; mode_changed = 1; } // 发送 '1' -> 1档低速 LOW
                    else if (cmd == '2') { fan_mode = 2; mode_changed = 1; } // 发送 '2' -> 2档中速 MID
                    else if (cmd == '3') { fan_mode = 3; mode_changed = 1; } // 发送 '3' -> 3档高速 HIGH
                    else if (cmd == '4') { fan_mode = 0; mode_changed = 1; } // 发送 '4' -> 自动温控 AUTO (完美还原4号键)
                    else if (cmd == '0') { fan_mode = 4; mode_changed = 1; } // 发送 '0' -> 关机待机 OFF  (相当于物理键盘的12号键)

                    if (mode_changed) {
                        buzzer_set(1); delay_ms(50); buzzer_set(0); 
                        fan_core_controller(current_temp, current_humi);
                        update_oled_time();
                    }
                }
                atk_ble03_uart_rx_restart(); // 极其重要：处理完毕后必须清空缓冲区
            }
        }
        
        if (g_usart_rx_sta & 0x8000) {  
            g_usart_rx_sta = 0; 
        }

        if (tim2_seconds != last_sec) {
            last_sec = tim2_seconds;
            if (sys_mode == 0) {
                time_carry(); 
                
                if (cd_active == 1) {
                    if (cd_total_sec > 0) {
                        cd_total_sec--;
                    }
                    if (cd_total_sec == 0) { 
                        cd_active = 0; 
                        fan_mode = 4;  
                        
                        buzzer_set(1); delay_ms(300); buzzer_set(0); delay_ms(100);
                        buzzer_set(1); delay_ms(300); buzzer_set(0); delay_ms(100);
                        buzzer_set(1); delay_ms(500); buzzer_set(0);
                        
                        fan_core_controller(current_temp, current_humi);
                    }
                }
            }
            DHT11_Read_Data(&current_temp, &current_humi);

            if (sys_mode == 0) {
                char status_str[64];
                sprintf(status_str, "=> Status: T:%02dC, H:%02d%%, RPM:%04d\r\n", current_temp, current_humi, fan_rpm);
                printf("%s", status_str); 
                
                if (atk_ble03_get_conn_sta() == ATK_BLE03_CONNECTED) {
                    atk_ble03_uart_printf(status_str);
                }
            }

            if (sys_mode == 0) {
                if (fan_mode == 0)      show_single_led(1, ws281x_color(0, 25, 25)); 
                else if (fan_mode == 1) show_single_led(1, ws281x_color(0, 25, 0));  
                else if (fan_mode == 2) show_single_led(1, ws281x_color(25, 25, 0)); 
                else if (fan_mode == 3) show_single_led(1, ws281x_color(25, 0, 0));  
                else if (fan_mode == 4) show_single_led(1, ws281x_color(0, 0, 0)); 
                
                fan_core_controller(current_temp, current_humi);
                update_oled_time(); 
            }
        }

        if ((sys_mode == 1 || sys_mode == 2) && blink_flag != last_blink) {
            last_blink = blink_flag;
            update_oled_time(); 
        }

        if (sys_mode != last_sys_mode) {
            if (sys_mode == 0) { 
                oled_clear(); 
                oled_show_string(24, 16, "SETTING OK", 16); 
                oled_refresh_gram();
                show_single_led(4, ws281x_color(0, 25, 0));
                
                uint16_t anim_wait = 100; 
                while(anim_wait > 0) {
                    delay_ms(10); 
                    anim_wait--;
                    if (tim2_seconds != last_sec) {
                        last_sec = tim2_seconds;
                        time_carry(); 
                        if (cd_active && cd_total_sec > 0) cd_total_sec--;
                    }
                }
                oled_clear(); 
                update_oled_time(); 
            }
            last_sys_mode = sys_mode;
        }
    }
}
