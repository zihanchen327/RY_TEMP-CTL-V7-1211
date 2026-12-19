#ifndef __VFD_H_
#define __VFD_H_

#include "main.h"






extern uint8_t VFD_RX[];
extern uint8_t VFD_TX[];
extern uint8_t VFD_Status;
extern uint8_t VFD_RX_Flag;


void VFD_Command(void);
void Set_VFD_SegmentSpeed(void);//Œ¥ π”√
void VFD_Run(void);
void Get_VFD_Status(void);
void Set_VFD_Run(uint8_t Run,uint8_t Speed);

uint16_t CRC_chk(uint8_t* data,uint8_t length);
uint16_t Modbus_CRC16( uint8_t *puchMsg, uint16_t usDataLen );
void VFD_Receiver(void);



#endif
