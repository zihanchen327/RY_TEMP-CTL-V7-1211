/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    usart.c
  * @brief   This file provides code for the configuration
  *          of the USART instances.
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
/* Includes ------------------------------------------------------------------*/
#include "usart.h"

/* USER CODE BEGIN 0 */
uint8_t IAP_RX_Buffer[2100];
uint8_t	IAP_TX_Buffer[300];
uint8_t RX_Receive_State;
/* USER CODE END 0 */

UART_HandleTypeDef huart3;

/* USART3 init function */

void MX_USART3_UART_Init(void)
{

  /* USER CODE BEGIN USART3_Init 0 */
	uint8_t Res[1];
  /* USER CODE END USART3_Init 0 */

  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 115200;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */
	__HAL_UART_ENABLE_IT(&huart3,UART_IT_RXNE);
	HAL_UART_Receive_IT(&huart3,Res,1);        // 初始化中打开串口1接收中断
  /* USER CODE END USART3_Init 2 */

}

void HAL_UART_MspInit(UART_HandleTypeDef* uartHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(uartHandle->Instance==USART3)
  {
  /* USER CODE BEGIN USART3_MspInit 0 */

  /* USER CODE END USART3_MspInit 0 */
    /* USART3 clock enable */
    __HAL_RCC_USART3_CLK_ENABLE();

    __HAL_RCC_GPIOD_CLK_ENABLE();
    /**USART3 GPIO Configuration
    PD8     ------> USART3_TX
    PD9     ------> USART3_RX
    */
    GPIO_InitStruct.Pin = GPIO_PIN_8;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_9;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

    __HAL_AFIO_REMAP_USART3_ENABLE();

    /* USART3 interrupt Init */
    HAL_NVIC_SetPriority(USART3_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(USART3_IRQn);
  /* USER CODE BEGIN USART3_MspInit 1 */

  /* USER CODE END USART3_MspInit 1 */
  }
}

void HAL_UART_MspDeInit(UART_HandleTypeDef* uartHandle)
{

  if(uartHandle->Instance==USART3)
  {
  /* USER CODE BEGIN USART3_MspDeInit 0 */

  /* USER CODE END USART3_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_USART3_CLK_DISABLE();

    /**USART3 GPIO Configuration
    PD8     ------> USART3_TX
    PD9     ------> USART3_RX
    */
    HAL_GPIO_DeInit(GPIOD, GPIO_PIN_8|GPIO_PIN_9);

    /* USART3 interrupt Deinit */
    HAL_NVIC_DisableIRQ(USART3_IRQn);
  /* USER CODE BEGIN USART3_MspDeInit 1 */

  /* USER CODE END USART3_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */

/***********************************************************************************************
 * 名    称: IAP_UART_Receive()
 * 功    能: 串口接收中断
 * 入口参数: uint8_t RetComd
 *					 USART_TypeDef* USARTx	
 * 出口参数: 无
***********************************************************************************************/

void IAP_UART_Receive()
{
	static uint8_t SysRecState = HEADER;
	static uint16_t UART_RxIndx = 0,DataLength = 0;
	uint8_t Data,CheckSum = 0;
	uint16_t i = 0;
	if(__HAL_UART_GET_FLAG(&huart3,UART_FLAG_RXNE))
	{
		__HAL_UART_CLEAR_FLAG(&huart3,UART_FLAG_RXNE);
		Data = (uint8_t)huart3.Instance->DR;
		if(IAP_UART_TimeOut == 0)
		{
			UART_RxIndx = 0;
			DataLength = 0;
			SysRecState = HEADER;
		}
		if(RX_Receive_State == 1)
		{
			UART_RxIndx = 0;
			SysRecState = HEADER;	
		}
		else
		{
			switch(SysRecState)
			{
				case HEADER:
					if(Data == 0xAA)
					{
						UART_RxIndx = 0;					
						IAP_UART_TimeOut = 5;
						IAP_RX_Buffer[UART_RxIndx++] = Data;
						SysRecState = ADDRESS;
					}
					else SysRecState = HEADER;
					break;
				case ADDRESS:
					if(Data == 0x01)
					{
						DataLength = 0;					
						IAP_UART_TimeOut = 5;
						IAP_RX_Buffer[UART_RxIndx++] = Data;
						SysRecState = PACKAGELENGTH_H;
					}
					else SysRecState = HEADER;
					break;					
				case PACKAGELENGTH_H:
						IAP_UART_TimeOut = 5;
						IAP_RX_Buffer[UART_RxIndx++] = Data;
						DataLength = (Data<<8)&0xff00;
						SysRecState = PACKAGELENGTH_L;
					break;
				case PACKAGELENGTH_L:
						IAP_UART_TimeOut = 5;
						IAP_RX_Buffer[UART_RxIndx++] = Data;
						DataLength += Data;
						SysRecState = COMMANDDATD;
					break;				
				case COMMANDDATD:
					if(UART_RxIndx<DataLength-1)
					{
						IAP_UART_TimeOut = 5;
						IAP_RX_Buffer[UART_RxIndx++] = Data;
					}
					else
					{
						IAP_RX_Buffer[UART_RxIndx++] = Data;
						CheckSum = 0;
						for(i = 0;i<UART_RxIndx-1;i++)
						{
							CheckSum += IAP_RX_Buffer[i];
						}
						if(CheckSum == IAP_RX_Buffer[UART_RxIndx-1])
						{
							RX_Receive_State = 1;
							UART_RxIndx = 0;
						}
						else
						{
							Return_OperateState(&huart3,RESPONSE_VerifyError);
						}
						SysRecState = HEADER;
					}
					break;
			}
		}
	}	
}	

/***********************************************************************************************
 * 名    称: Return_OperateState()
 * 功    能: 返回操作状态
 * 入口参数: uint8_t RetComd
 *					 USART_TypeDef* USARTx	
 * 出口参数: 无
***********************************************************************************************/

void Return_OperateState(UART_HandleTypeDef *huart,uint8_t RetComd)
{		 
	uint8_t	CheckSum=0;
	IAP_TX_Buffer[0] = 0xAB;					//发送头码
	IAP_TX_Buffer[1] = 0x04;
	IAP_TX_Buffer[2] = RetComd;			
	CheckSum = RetComd+0x04;	
	IAP_TX_Buffer[3] = CheckSum;
	HAL_GPIO_WritePin(RE_GPIO_Port,RE_Pin,GPIO_PIN_SET);
	HAL_UART_Transmit(huart, IAP_TX_Buffer, 0x04, 200);
	HAL_GPIO_WritePin(RE_GPIO_Port,RE_Pin,GPIO_PIN_RESET);
}

/***********************************************************************************************
 * 名    称: Return_DataFrame()
 * 功    能: 返回数据信息
 * 入口参数: uint8_t* SourceBuffer
 *					 uint8_t DataLength
 *					 USART_TypeDef* USARTx
 * 返 回 值: 无
 * 说    明: 无
***********************************************************************************************/

void Return_DataFrame(UART_HandleTypeDef *huart,uint8_t* SourceBuffer,uint8_t DataLength)
{		 
	uint8_t	i,TempDataLength,CheckSum=0;
	TempDataLength = DataLength+4;
 					
	IAP_TX_Buffer[0] = 0xAB;					//发送头码
	CheckSum += TempDataLength;
	IAP_TX_Buffer[1] = TempDataLength;	
	CheckSum += RESPONSE_OperationSuccess;
	IAP_TX_Buffer[2] = RESPONSE_OperationSuccess;
	for(i=0;i<DataLength;i++)
	{	 		 
		IAP_TX_Buffer[i+3] = *SourceBuffer;
		CheckSum += *(SourceBuffer++);
	}
	IAP_TX_Buffer[TempDataLength-1] = CheckSum;
	HAL_GPIO_WritePin(RE_GPIO_Port,RE_Pin,GPIO_PIN_SET);
	HAL_UART_Transmit(huart, IAP_TX_Buffer, TempDataLength, 200);
	HAL_GPIO_WritePin(RE_GPIO_Port,RE_Pin,GPIO_PIN_RESET);
}

/* USER CODE END 1 */
