#ifndef __APPLICATION_H__
#define __APPLICATION_H__


#include "main.h"


/*****************************宏定义*******************************************************/
#define HEADER								0
#define PACKAGELENGTH					1
#define COMMANDDATD						2

extern uint8_t RX_Receive_State;                	// 串口接收完成标记


void System_Command(void);
void Application(void);
void Get_All_Temp_To_Array(void);

void System_UART_Receiver(uint8_t rx_data);
void RS485_Receive_Byte(uint8_t rx_data);
void RS485_Send_String(char *str);

void Send_Temp_String(uint8_t channel, uint16_t temp_val);
void Send_All_Temp_Array_HEX(uint16_t *temp_array);
void Send_All_Calib_HEX(int16_t *offset_array);


#endif /* __APPLICATION_H__ */
