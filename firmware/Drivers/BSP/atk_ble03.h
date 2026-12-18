/**
 ****************************************************************************************************
 * @file        atk_ble03.h
 * @author      正点原子团队(ALIENTEK) / 优化：风扇项目适配版
 * @version     V2.0 (极简透传驱动头文件)
 ****************************************************************************************************
 */

#ifndef __ATK_BLE03_H
#define __ATK_BLE03_H

#include "./SYSTEM/sys/sys.h"

/* ======================================================================== */
/* ======= 战舰 STM32F103 开发板 ATK-MODULE 接口引脚定义 (极其重要) ======= */
/* ======================================================================== */

// 1. KEY / EN (电源使能引脚) -> 连接到开发板的 PA4
#define ATK_BLE03_LDO_GPIO_PORT         GPIOA
#define ATK_BLE03_LDO_GPIO_PIN          GPIO_PIN_4
#define ATK_BLE03_LDO_GPIO_CLK_ENABLE() do{ __HAL_RCC_GPIOA_CLK_ENABLE(); }while(0)

// 2. LED / STA (蓝牙连接状态引脚) -> 连接到开发板的 PA15
#define ATK_BLE03_STA_GPIO_PORT         GPIOA
#define ATK_BLE03_STA_GPIO_PIN          GPIO_PIN_15
#define ATK_BLE03_STA_GPIO_CLK_ENABLE() do{ __HAL_RCC_GPIOA_CLK_ENABLE(); }while(0)


/* ======================================================================== */
/* ======================== 硬件控制与状态读取宏 ========================== */
/* ======================================================================== */

// 读取 STA 引脚电平 (高电平表示手机已连接，低电平表示未连接)
#define ATK_BLE03_READ_STA()            HAL_GPIO_ReadPin(ATK_BLE03_STA_GPIO_PORT, ATK_BLE03_STA_GPIO_PIN)

// 控制 EN 引脚电平 (1 为开启蓝牙模块供电，0 为断电休眠)
#define ATK_BLE03_LDO(x)                do{ x ? \
                                            HAL_GPIO_WritePin(ATK_BLE03_LDO_GPIO_PORT, ATK_BLE03_LDO_GPIO_PIN, GPIO_PIN_SET) : \
                                            HAL_GPIO_WritePin(ATK_BLE03_LDO_GPIO_PORT, ATK_BLE03_LDO_GPIO_PIN, GPIO_PIN_RESET); \
                                        }while(0)

/* ======================================================================== */
/* ========================== 错误码与枚举定义 ============================ */
/* ======================================================================== */

#define ATK_BLE03_EOK       0   // 没有错误
#define ATK_BLE03_ERROR     1   // 通用错误
#define ATK_BLE03_ETIMEOUT  2   // 超时错误
#define ATK_BLE03_EINVAL    3   // 参数错误

// 蓝牙连接状态枚举
typedef enum
{
    ATK_BLE03_DISCONNECTED = 0, // 未连接
    ATK_BLE03_CONNECTED,        // 已连接
} atk_ble03_conn_sta_t;


/* ======================================================================== */
/* ======================== 核心功能接口 (API) ============================ */
/* ======================================================================== */

/* 基础驱动接口 (在 atk_ble03.c 中实现) */
void atk_ble03_init(uint32_t baudrate);
atk_ble03_conn_sta_t atk_ble03_get_conn_sta(void);
uint8_t atk_ble03_send_at_cmd(char *cmd, char *ack, uint32_t timeout);

/* 串口底层接口 (通常在正点原子官方的 atk_ble03_uart.c 中实现) */
void atk_ble03_uart_init(uint32_t baudrate);
void atk_ble03_uart_printf(char *fmt, ...);
uint8_t *atk_ble03_uart_rx_get_frame(void);
void atk_ble03_uart_rx_restart(void);

#endif
