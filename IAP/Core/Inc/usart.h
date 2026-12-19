/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    usart.h
  * @brief   This file contains all the function prototypes for
  *          the usart.c file
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __USART_H__
#define __USART_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */
#include "tim.h"

/*****************************宏定义*******************************************************/
#define HEADER						0
#define ADDRESS						1
#define PACKAGELENGTH_H		2
#define PACKAGELENGTH_L		3
#define COMMANDDATD				4


typedef enum
{
	RESPONSE_Correct					=	0x01,			//命令正确
	RESPONSE_Error						=	0x02,   	//命令错误
	RESPONSE_VoidCom					=	0x03,    	//命令无效
	RESPONSE_Void							=	0x55, 		//空应答
	RESPONSE_VoidCommand			=	0xFF,			//无效命令
	RESPONSE_VerifyError			=	0xAA,			//校验出错
	RESPONSE_OperationSuccess =	0x11,			//操作成功
	RESPONSE_OperationFail		=	0x22,			//操作失败
	RESPONSE_Busy							=	0x33,			//应答忙
}Ack;


/* USER CODE END Includes */

extern UART_HandleTypeDef huart3;

/* USER CODE BEGIN Private defines */
extern uint8_t IAP_TX_Buffer[];
extern uint8_t IAP_RX_Buffer[];
extern uint8_t RX_Receive_State;
/* USER CODE END Private defines */

void MX_USART3_UART_Init(void);

/* USER CODE BEGIN Prototypes */
void IAP_UART_Receive(void);
void Return_OperateState(UART_HandleTypeDef *huart,uint8_t RetComd);
void Return_DataFrame(UART_HandleTypeDef *huart,uint8_t* SourceBuffer,uint8_t DataLength);
/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __USART_H__ */

