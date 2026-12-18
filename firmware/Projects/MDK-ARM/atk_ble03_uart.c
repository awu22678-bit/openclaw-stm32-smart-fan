/**
 ****************************************************************************************************
 * @file        atk_ble03_uart.c
 * @author      正点原子团队(ALIENTEK)
 * @version     V1.0
 * @date        2024-06-01
 * @brief       ATK-BLE03模块UART接口驱动代码
 * @license     Copyright (c) 2020-2032, 广州市星翼电子科技有限公司
 ****************************************************************************************************
 * @attention
 *
 * 实验平台:正点原子 STM32F103开发板
 * 在线视频:www.yuanzige.com
 * 技术论坛:www.openedv.com
 * 公司网址:www.alientek.com
 * 购买地址:openedv.taobao.com
 *
 ****************************************************************************************************
 */
#include "./BSP/atk_ble03_uart.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static UART_HandleTypeDef g_uart_handle;                    /* ATK-BLE03 UART */
static struct
{
    uint8_t buf[ATK_BLE03_UART_RX_BUF_SIZE];                /* 帧接收缓冲 */
    struct
    {
        uint16_t len    : 15;                               /* 帧接收长度，sta[14:0] */
        uint16_t finsh  : 1;                                /* 帧接收完成标志，sta[15] */
    } sta;                                                  /* 帧状态信息 */
} g_uart_rx_frame = {0};                                    /* ATK-BLE03 UART接收帧缓冲信息结构体 */
static uint8_t g_uart_tx_buf[ATK_BLE03_UART_TX_BUF_SIZE];   /* ATK-BLE03 UART发送缓冲 */

/**
 * @brief       ATK-BLE03 UART printf
 * @param       fmt: 待打印的数据
 * @retval      无
 */
void atk_ble03_uart_printf(char *fmt, ...)
{
    va_list ap;
    uint16_t len;
    uint8_t cmd[1000];
    
    va_start(ap, fmt);
    vsprintf((char *)g_uart_tx_buf, fmt, ap);
    va_end(ap);
    
//    len = strlen ((const char *)g_uart_tx_buf);
//    strcat((char *)g_uart_tx_buf, "\r\n");                                 /* 在格式化后的字符串末尾添加换行符 */
//    len += 2; // 加上换行符的长度
    
    len = sprintf((char *)cmd,"%s\r\n",g_uart_tx_buf);
    //len = strlen((const char *)cmd);
      
    HAL_UART_Transmit(&g_uart_handle, cmd, len, HAL_MAX_DELAY);
}

/**
 * @brief       ATK-BLE03 UART重新开始接收数据
 * @param       无
 * @retval      无
 */
void atk_ble03_uart_rx_restart(void)
{
    g_uart_rx_frame.sta.len     = 0;
    g_uart_rx_frame.sta.finsh   = 0;
}

/**
 * @brief       获取ATK-BLE03 UART接收到的一帧数据
 * @param       无
 * @retval      NULL: 未接收到一帧数据
 *              其他: 接收到的一帧数据
 */
uint8_t *atk_ble03_uart_rx_get_frame(void)
{
    if (g_uart_rx_frame.sta.finsh == 1)
    {
        g_uart_rx_frame.buf[g_uart_rx_frame.sta.len] = '\0';
        return g_uart_rx_frame.buf;
    }
    else
    {
        return NULL;
    }
}

/**
 * @brief       获取ATK-BLE03 UART接收到的一帧数据的长度
 * @param       无
 * @retval      0   : 未接收到一帧数据
 *              其他: 接收到的一帧数据的长度
 */
uint16_t atk_ble03_uart_rx_get_frame_len(void)
{
    if (g_uart_rx_frame.sta.finsh == 1)
    {
        return g_uart_rx_frame.sta.len;
    }
    else
    {
        return 0;
    }
}

/**
 * @brief       ATK-BLE03 UART初始化 (完全独立版，无需修改 usart.c)
 * @param       baudrate: UART通讯波特率
 * @retval      无
 */
void atk_ble03_uart_init(uint32_t baudrate)
{
    // 1. 手动开启 USART3 和 GPIOB 的时钟
    __HAL_RCC_USART3_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    
    // 2. 配置 PB10 (TX) 和 PB11 (RX)
    GPIO_InitTypeDef gpio_init = {0};
    gpio_init.Pin = GPIO_PIN_10; 
    gpio_init.Mode = GPIO_MODE_AF_PP;
    gpio_init.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &gpio_init);

    gpio_init.Pin = GPIO_PIN_11;
    gpio_init.Mode = GPIO_MODE_INPUT;
    gpio_init.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOB, &gpio_init);

    // 3. 开启 USART3 的 NVIC 中断
    HAL_NVIC_SetPriority(USART3_IRQn, 3, 0);
    HAL_NVIC_EnableIRQ(USART3_IRQn);

    // 4. 初始化串口参数
    g_uart_handle.Instance          = USART3; 
    g_uart_handle.Init.BaudRate     = baudrate;                     
    g_uart_handle.Init.WordLength   = UART_WORDLENGTH_8B;           
    g_uart_handle.Init.StopBits     = UART_STOPBITS_1;              
    g_uart_handle.Init.Parity       = UART_PARITY_NONE;             
    g_uart_handle.Init.Mode         = UART_MODE_TX_RX;              
    g_uart_handle.Init.HwFlowCtl    = UART_HWCONTROL_NONE;          
    g_uart_handle.Init.OverSampling = UART_OVERSAMPLING_16;         
    HAL_UART_Init(&g_uart_handle);                                  

    // 5. 手动开启 接收中断(RXNE) 和 空闲中断(IDLE) 
    __HAL_UART_ENABLE_IT(&g_uart_handle, UART_IT_RXNE);
    __HAL_UART_ENABLE_IT(&g_uart_handle, UART_IT_IDLE);
}

/**
 * @brief       ATK-BLE03 UART中断回调函数
 * @param       无
 * @retval      无
 */
void ATK_BLE03_UART_IRQHandler(void)
{
    uint8_t tmp;
    
    if (__HAL_UART_GET_FLAG(&g_uart_handle, UART_FLAG_ORE) != RESET)        /* UART接收过载错误中断 */
    {
        __HAL_UART_CLEAR_OREFLAG(&g_uart_handle);                           /* 清除接收过载错误中断标志 */
        (void)g_uart_handle.Instance->SR;                                   /* 先读SR寄存器，再读DR寄存器 */
        (void)g_uart_handle.Instance->DR;
    }
    
    if (__HAL_UART_GET_FLAG(&g_uart_handle, UART_FLAG_RXNE) != RESET)       /* UART接收中断 */
    {
        HAL_UART_Receive(&g_uart_handle, &tmp, 1, HAL_MAX_DELAY);           /* UART接收数据 */
        
        if (g_uart_rx_frame.sta.len < (ATK_BLE03_UART_RX_BUF_SIZE - 1))     /* 判断UART接收缓冲是否溢出
                                                                             * 留出一位给结束符'\0'
                                                                             */
        {
            g_uart_rx_frame.buf[g_uart_rx_frame.sta.len] = tmp;             /* 将接收到的数据写入缓冲 */
            g_uart_rx_frame.sta.len++;                                      /* 更新接收到的数据长度 */
        }
        else                                                                /* UART接收缓冲溢出 */
        {
            g_uart_rx_frame.sta.len = 0;                                    /* 覆盖之前收到的数据 */
            g_uart_rx_frame.buf[g_uart_rx_frame.sta.len] = tmp;             /* 将接收到的数据写入缓冲 */
            g_uart_rx_frame.sta.len++;                                      /* 更新接收到的数据长度 */
        }
    }
    
    if (__HAL_UART_GET_FLAG(&g_uart_handle, UART_FLAG_IDLE) != RESET)       /* UART总线空闲中断 */
    {
        g_uart_rx_frame.sta.finsh = 1;                                      /* 标记帧接收完成 */
        
        __HAL_UART_CLEAR_IDLEFLAG(&g_uart_handle);                          /* 清除UART总线空闲中断 */
    }
}

