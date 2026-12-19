#ifndef __RTD_Driver_H__
#define __RTD_Driver_H__


#include "main.h"

void RTD_Driver_WriteReg(uint8_t reg, uint8_t data);
uint8_t RTD_Driver_ReadReg(uint8_t reg);
void RTD_Driver_Init(void);
uint16_t RTD_Driver_Read_Temp(void);

#endif /* __RTD_Driver_H__ */
