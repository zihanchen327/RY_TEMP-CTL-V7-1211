#ifndef __IAP_H_
#define __IAP_H_

#include "main.h"
#include "usart.h"
#include "string.h"
#include "stdio.h"

typedef  void (*iapfun)(void);				//定义一个函数类型的参数.   

#define STM32_FLASH_SIZE 256 	 		//所选STM32的FLASH容量大小(单位为K)

#if STM32_FLASH_SIZE < 256
#define STM_SECTOR_SIZE 1024 //字节
#else
#define STM_SECTOR_SIZE 2048
#endif

#define STM32_FLASH_BASE    0x08000000   	//STM32 FLASH的起始地址
#define FLASH_APP1_ADDR			0x08009000  	//应用程序起始地址(存放在FLASH)
#define FLASH_APP1_Status		0x08008800  	//状态存放地址



#define Info_Query						0xFF		//读版本
#define Write_IAP_Flash    		0xF0		//写入IAP数据
#define Set_IAP_Status    		0xF1		//设置IAP状态
#define Read_IAP_Status    		0xF2		//读取IAP状态
#define Read_IAP_Flash    		0xF3		//读取IAPFlash









void IAP_Command(void);	 
uint8_t IAP_Write_Appbin(uint32_t WriteAddr,uint8_t *pBuffer,uint32_t NumToWrite);	 
void IAP_Load_APP(uint32_t appxaddr);			//跳转到APP程序执行
void MSR_MSP(uint32_t addr);	//设置堆栈地址
void RunLED(void);
void TIM4_Global_Interrupt(void);
uint16_t Read_FLASH_Flag(uint32_t Addr);
void Read_FLASH_Data(uint8_t* Data,uint8_t Length,uint32_t Addr);


#endif
