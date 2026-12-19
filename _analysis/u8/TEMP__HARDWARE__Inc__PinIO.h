#ifndef __PINIO_H__
#define __PINIO_H__

#include "main.h"

// LED 杈撳嚭鎺у埗瀹?(OUT1-OUT4)
#define Set_P_OUT1			HAL_GPIO_WritePin(C_P_OUT1_GPIO_Port,C_P_OUT1_Pin,GPIO_PIN_SET)
#define Reset_P_OUT1		HAL_GPIO_WritePin(C_P_OUT1_GPIO_Port,C_P_OUT1_Pin,GPIO_PIN_RESET)
#define Set_P_OUT2			HAL_GPIO_WritePin(C_P_OUT2_GPIO_Port,C_P_OUT2_Pin,GPIO_PIN_SET)
#define Reset_P_OUT2		HAL_GPIO_WritePin(C_P_OUT2_GPIO_Port,C_P_OUT2_Pin,GPIO_PIN_RESET)
#define Set_P_OUT3			HAL_GPIO_WritePin(C_P_OUT3_GPIO_Port,C_P_OUT3_Pin,GPIO_PIN_SET)
#define Reset_P_OUT3		HAL_GPIO_WritePin(C_P_OUT3_GPIO_Port,C_P_OUT3_Pin,GPIO_PIN_RESET)
#define Set_P_OUT4			HAL_GPIO_WritePin(C_P_OUT4_GPIO_Port,C_P_OUT4_Pin,GPIO_PIN_SET)
#define Reset_P_OUT4		HAL_GPIO_WritePin(C_P_OUT4_GPIO_Port,C_P_OUT4_Pin,GPIO_PIN_RESET)

// 鍦板潃鎷ㄧ爜寮€鍏宠鍙栧畯
#define Get_ADD1				HAL_GPIO_ReadPin(ADD1_GPIO_Port,ADD1_Pin)
#define Get_ADD2				HAL_GPIO_ReadPin(ADD2_GPIO_Port,ADD2_Pin)
#define Get_ADD3				HAL_GPIO_ReadPin(ADD3_GPIO_Port,ADD3_Pin)
#define Get_ADD4			  HAL_GPIO_ReadPin(ADD4_GPIO_Port,ADD4_Pin)

// LED 鎺у埗鍑芥暟
void SetLed(uint8_t index, uint8_t state);
void SetAllLed(uint8_t mask);
uint8_t GetBoardAddress(void);

#endif /* __PINIO_H__ */
