#ifndef __IIC_H_
#define __IIC_H_

#include "main.h"


#define IIC_24C_Delay		500		//操作24C16延时

typedef volatile unsigned long vulong_t;

#define _24C01_		0
#define _24C02_		1
#define _24C04_		2
#define _24C08_		3
#define _24C16_		4
#define _24C32_		5
#define _24C64_		6
#define _24C128_	7
#define _24C256_	8
#define _24C512_	9


#define MAC_Address 				0x00		//MAC地址
#define Device_Address     	0xA0		//器件地址


#define _ACK_			1 		//确认(在发送完数据后发确认信号表示发送正确  )
#define _NACK_		0			//不确认


extern uint8_t IIC_24C_Write[];
extern uint8_t IIC_24C_Read[];


void I2C_delay(uint16_t cnt);
ErrorStatus I2C_Start(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt);
void I2C_Stop(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt);
void I2C_Ack(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt);
void I2C_NoAck(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt);
ErrorStatus I2C_WaitAck(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt);
void I2C_SendByte(uint8_t SendByte,vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt);
uint8_t I2C_ReceiveByte(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt);
ErrorStatus I2C_WriteLengthByte(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt,uint8_t *WDATA,uint8_t Length);
ErrorStatus I2C_SendLenByte(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt,uint8_t *WDATA,uint8_t Length);
ErrorStatus I2C_SendOneByte(uint8_t WDATA,vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt);
ErrorStatus I2C_ReadLenByte(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt,uint8_t *RDATA,uint32_t Length);
ErrorStatus Write24Cxx(uint8_t*	Buff,	uint32_t NByte,uint8_t DevAddr,uint32_t WordAddr,uint8_t Device);
ErrorStatus Read24Cxx(uint8_t*	Buff,	uint32_t NByte,uint8_t DevAddr,uint32_t WordAddr,uint8_t Device);


#endif
