#ifndef __PT100_Switch_H__
#define __PT100_Switch_H__


#include "main.h"

void PT100_Channel_Init(void);
void PT100_Select_Channel(uint8_t channel);

#define EN_MUX1()  		HAL_GPIO_WritePin(EN_MUX1_GPIO_Port,EN_MUX1_Pin,GPIO_PIN_RESET)
#define DIS_MUX1()  	HAL_GPIO_WritePin(EN_MUX1_GPIO_Port,EN_MUX1_Pin,GPIO_PIN_SET)
#define EN_MUX2()  		HAL_GPIO_WritePin(EN_MUX2_GPIO_Port,EN_MUX2_Pin,GPIO_PIN_RESET)
#define DIS_MUX2()  	HAL_GPIO_WritePin(EN_MUX2_GPIO_Port,EN_MUX2_Pin,GPIO_PIN_SET)

#define SET_S0()  		HAL_GPIO_WritePin(S0_GPIO_Port,S0_Pin,GPIO_PIN_SET)
#define RESET_S0()  	HAL_GPIO_WritePin(S0_GPIO_Port,S0_Pin,GPIO_PIN_RESET)
#define SET_S1()  		HAL_GPIO_WritePin(S1_GPIO_Port,S1_Pin,GPIO_PIN_SET)
#define RESET_S1()  	HAL_GPIO_WritePin(S1_GPIO_Port,S1_Pin,GPIO_PIN_RESET)


#endif /* __PT100_Switch_H__ */
