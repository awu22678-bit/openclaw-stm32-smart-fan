#ifndef __ATK_BLE03_UART_H
#define __ATK_BLE03_UART_H

#include "./SYSTEM/sys/sys.h"

/* ======================================================================== */
/* ================== 蓝牙底层通信串口定义 (战舰板 USART3) ================== */
/* ======================================================================== */

/* 串口接收/发送缓冲区大小 (最大支持 1024 字节) */
#define ATK_BLE03_UART_RX_BUF_SIZE      1024
#define ATK_BLE03_UART_TX_BUF_SIZE      1024

/* 绑定到 STM32 的 USART3 (因为战舰板 PB10/PB11 对应 USART3) */
#define ATK_BLE03_UART_INTERFACE        USART3

/* 中断处理函数重定向 */
/* 重点：将 ALIENTEK 写的自定义中断名映射到真实的 USART3 硬件中断上 */
#define ATK_BLE03_UART_IRQHandler       USART3_IRQHandler

/* ======================================================================== */
/* ======================== 外部可调用的接口声明 ========================== */
/* ======================================================================== */

void atk_ble03_uart_init(uint32_t baudrate);
void atk_ble03_uart_printf(char *fmt, ...);
void atk_ble03_uart_rx_restart(void);
uint8_t *atk_ble03_uart_rx_get_frame(void);
uint16_t atk_ble03_uart_rx_get_frame_len(void);

#endif
