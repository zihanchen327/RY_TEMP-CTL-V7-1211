#ifndef __RS485_H__
#define __RS485_H__

#include "main.h"

#define RS485_TX_ENABLE()  	HAL_GPIO_WritePin(DE_485_GPIO_Port,DE_485_Pin,GPIO_PIN_SET)
#define RS485_RX_ENABLE()  	HAL_GPIO_WritePin(DE_485_GPIO_Port,DE_485_Pin,GPIO_PIN_RESET)

#endif /* __RS485_H__ */
