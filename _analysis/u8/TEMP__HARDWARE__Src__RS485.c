#include "RS485.h"
#include "usart.h"
#include <stdio.h>
#include <string.h>



/** * @brief  RS485发送字符串函数 (等待发送完成) 
* @param  str: 要发送的字符串指针 
*/

void RS485_Send_String(char *str)
{
    uint16_t len = strlen(str); 
    RS485_TX_ENABLE(); 
    HAL_UART_Transmit(&huart2, (uint8_t *)str, len, 1000); 
    // 等底层硬件把最后一个 bit 发送
    while(__HAL_UART_GET_FLAG(&huart2, UART_FLAG_TC) == RESET);
    RS485_RX_ENABLE(); 
}

// 用于调试单个弹头温度 25.30 ℃

void Send_Temp_String(uint8_t channel, uint16_t temp_val)
{
    char str_buf[64]; 
    
    sprintf(str_buf, "CH%d Temp: %.2f C\r\n", channel, temp_val / 100.0);
    RS485_Send_String(str_buf);
}
