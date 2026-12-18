/**
 ****************************************************************************************************
 * @file        atk_ble03.c
 * @author      正点原子团队(ALIENTEK) / 优化：风扇项目适配版
 * @version     V2.0 (去除冗余 LCD 依赖，极简透传驱动)
 ****************************************************************************************************
 */
#include "./BSP/atk_ble03.h"
#include "./SYSTEM/delay/delay.h"
#include "./SYSTEM/usart/usart.h"
#include <string.h>
#include <stdio.h>

/**
 * @brief       ATK-BLE03硬件初始化 (只初始化状态引脚和电源使能引脚)
 * @param       无
 * @retval      无
 */
static void atk_ble03_hw_init(void)
{
    GPIO_InitTypeDef gpio_init_struct = {0};
    
    /* 使能时钟 */
    ATK_BLE03_STA_GPIO_CLK_ENABLE();
    ATK_BLE03_LDO_GPIO_CLK_ENABLE();
    
    /* 初始化STA引脚 (读取连接状态) */
    gpio_init_struct.Pin    = ATK_BLE03_STA_GPIO_PIN;
    gpio_init_struct.Mode   = GPIO_MODE_INPUT;
    gpio_init_struct.Pull   = GPIO_PULLDOWN;
    gpio_init_struct.Speed  = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(ATK_BLE03_STA_GPIO_PORT, &gpio_init_struct);
    
    /* 初始化LDO引脚 (电源使能) */
    gpio_init_struct.Pin    = ATK_BLE03_LDO_GPIO_PIN;
    gpio_init_struct.Mode   = GPIO_MODE_OUTPUT_PP;
    gpio_init_struct.Pull   = GPIO_PULLUP;
    gpio_init_struct.Speed  = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(ATK_BLE03_LDO_GPIO_PORT, &gpio_init_struct);
    
    ATK_BLE03_LDO(1); /* 默认开启LDO供电，唤醒蓝牙模块 */
}

/**
 * @brief       ATK-BLE03初始化
 * @param       buadrate: ATK-BLE03 UART通讯波特率 (固定使用 115200)
 */
void atk_ble03_init(uint32_t baudrate)
{
    atk_ble03_hw_init();            /* 对 LDO 和 STA 引脚初始化 */
    atk_ble03_uart_init(baudrate);  /* 对与蓝牙通信的串口3进行初始化 */
}

/**
 * @brief       获取ATK-BLE03连接状态
 * @retval      ATK_BLE03_CONNECTED   : 已连接
 * ATK_BLE03_DISCONNECTED: 未连接
 */
atk_ble03_conn_sta_t atk_ble03_get_conn_sta(void)
{
    if (ATK_BLE03_READ_STA() != 0)
    {
        return ATK_BLE03_CONNECTED;
    }
    return ATK_BLE03_DISCONNECTED;
}

/**
 * @brief       ATK-BLE03发送AT指令 (用于模块高级配置)
 * @param       cmd    : 待发送的AT指令
 * ack    : 等待的响应
 * timeout: 等待超时时间
 */
uint8_t atk_ble03_send_at_cmd(char *cmd, char *ack, uint32_t timeout)
{
    uint8_t *ret = NULL;

    atk_ble03_uart_rx_restart();
    atk_ble03_uart_printf("%s\r\n", cmd);
                     
    if ((ack == NULL) || (timeout == 0))
    {
        return ATK_BLE03_EOK;
    }
    else
    {
        while (timeout > 0)
        {
            ret = atk_ble03_uart_rx_get_frame();
            if (ret != NULL)
            {
                if (strstr((const char *)ret, ack) != NULL)
                {
                    return ATK_BLE03_EOK;
                }
                else
                {
                    atk_ble03_uart_rx_restart();
                }
            }
            timeout--;
            delay_ms(1);
        }
        return ATK_BLE03_ETIMEOUT;
    }
}
