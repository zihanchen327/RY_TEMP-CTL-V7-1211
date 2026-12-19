/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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
#ifndef __MAIN_H
#define __MAIN_H

/* 本文件中标注“新增逻辑”的段落，是“掌锐离线老化柜上3层”改造新增/改写的逻辑 */

/* 新增逻辑：通道数（掌锐离线老化柜上3层 = 1/2/3 层）。
   IO.h / APP.h 会在 PID.h 之前被展开，所以必须在这里定义。 */
#define MAX_PID_CHANNEL 3

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stdbool.h"
//#include "VFD.h"
#include "APP.h"
#include "stdio.h"
#include "IO.h"
#include "usart.h"
#include "IIC.h"

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

#define BITBAND(addr, bitnum) ((addr & 0xF0000000)+0x2000000+((addr &0xFFFFF)<<5)+(bitnum<<2)) 
#define MEM_ADDR(addr)  *((volatile unsigned long  *)(addr)) 
#define BIT_ADDR(addr, bitnum)   MEM_ADDR(BITBAND(addr, bitnum)) 
//IO口地址映射
#define GPIOA_ODR_Addr    (GPIOA_BASE+12) //0x4001080C 
#define GPIOB_ODR_Addr    (GPIOB_BASE+12) //0x40010C0C 
#define GPIOC_ODR_Addr    (GPIOC_BASE+12) //0x4001100C 
#define GPIOD_ODR_Addr    (GPIOD_BASE+12) //0x4001140C 
#define GPIOE_ODR_Addr    (GPIOE_BASE+12) //0x4001180C 
#define GPIOF_ODR_Addr    (GPIOF_BASE+12) //0x40011A0C    
#define GPIOG_ODR_Addr    (GPIOG_BASE+12) //0x40011E0C    

#define GPIOA_IDR_Addr    (GPIOA_BASE+8) //0x40010808 
#define GPIOB_IDR_Addr    (GPIOB_BASE+8) //0x40010C08 
#define GPIOC_IDR_Addr    (GPIOC_BASE+8) //0x40011008 
#define GPIOD_IDR_Addr    (GPIOD_BASE+8) //0x40011408 
#define GPIOE_IDR_Addr    (GPIOE_BASE+8) //0x40011808 
#define GPIOF_IDR_Addr    (GPIOF_BASE+8) //0x40011A08 
#define GPIOG_IDR_Addr    (GPIOG_BASE+8) //0x40011E08 

//IO口操作,只对单一的IO口!
//确保n的值小于16!
#define PAout(n)   BIT_ADDR(GPIOA_ODR_Addr,n)  //输出 
#define PAin(n)    BIT_ADDR(GPIOA_IDR_Addr,n)  //输入 

#define PBout(n)   BIT_ADDR(GPIOB_ODR_Addr,n)  //输出 
#define PBin(n)    BIT_ADDR(GPIOB_IDR_Addr,n)  //输入 

#define PCout(n)   BIT_ADDR(GPIOC_ODR_Addr,n)  //输出 
#define PCin(n)    BIT_ADDR(GPIOC_IDR_Addr,n)  //输入 

#define PDout(n)   BIT_ADDR(GPIOD_ODR_Addr,n)  //输出 
#define PDin(n)    BIT_ADDR(GPIOD_IDR_Addr,n)  //输入 

#define PEout(n)   BIT_ADDR(GPIOE_ODR_Addr,n)  //输出 
#define PEin(n)    BIT_ADDR(GPIOE_IDR_Addr,n)  //输入

#define PFout(n)   BIT_ADDR(GPIOF_ODR_Addr,n)  //输出 
#define PFin(n)    BIT_ADDR(GPIOF_IDR_Addr,n)  //输入

#define PGout(n)   BIT_ADDR(GPIOG_ODR_Addr,n)  //输出 
#define PGin(n)    BIT_ADDR(GPIOG_IDR_Addr,n)  //输入

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* 新增逻辑：以下输出语义按“掌锐离线老化柜上3层”重排（引脚编号未变） */
#define		Y00							PEout(3)	//1层热风机
#define		Y01							PEout(2)	//1层门锁
#define		Y02							PEout(1)	//2层热风机
#define		Y03							PEout(0)	//2层门锁
#define		Y04							PBout(9)	//3层热风机
#define		Y05							PBout(8)	//3层门锁
#define		Y06							PBout(7)	//1层排风机
#define		Y07							PBout(6)	//2层排风机
#define		Y10							PBout(5)	//3层排风机
#define		Y11							PDout(7)	//1层启动灯
#define		Y12							PDout(6)	//2层启动灯
#define		Y13							PDout(5)	//3层启动灯
#define		Y14							PDout(4)	//绿灯
#define		Y15							PDout(3)	//黄灯
#define		Y16							PDout(2)	//红灯
#define		Y17							PDout(1)	//负载排风机
#define		Y20							PDout(0)	//1层停止灯
#define		Y21							PCout(12)	//2层停止灯
#define		Y22							PCout(11)	//3层停止灯
#define		Y23							PCout(10)	//3层降温口关




#define		Y30							PAout(11)	//1层降温口开
#define		Y31							PDout(15)	//2层降温口开
#define		Y32							PDout(14)	//3层降温口开
#define		Y33							PDout(13)	//1层加热超温停止
#define		Y34							PDout(12)	//2层加热超温停止
#define		Y35							PBout(14)	//3层加热超温停止
#define		Y36							PBout(13)	//1层降温口关
#define		Y37							PBout(12)	//2层降温口关

/* ---------------- 新增逻辑：输出语义别名 ---------------- */
#define		DMP1_OPEN_OUT		Y30			//1层降温口开
#define		DMP2_OPEN_OUT		Y31			//2层降温口开
#define		DMP3_OPEN_OUT		Y32			//3层降温口开
#define		DMP1_CLOSE_OUT	Y36			//1层降温口关
#define		DMP2_CLOSE_OUT	Y37			//2层降温口关
#define		DMP3_CLOSE_OUT	Y23			//3层降温口关

#define		HEAT1_OT_STOP		Y33			//1层加热超温停止
#define		HEAT2_OT_STOP		Y34			//2层加热超温停止
#define		HEAT3_OT_STOP		Y35			//3层加热超温停止



#define		RE1							PAout(8)			//RS485->1
#define		RE2							PBout(15)			//RS485->2

#define		LEDG						PDout(11)			//绿灯
#define		LEDR						PDout(10)			//红灯

#define		IIC_SDA					PBout(11)
#define		IIC_SCL					PBout(10)
#define		IIC_Read_SDA		PBin(11)
#define		IIC_Read_SCL		PBin(10)


/* 新增逻辑：以下输入语义按“掌锐离线老化柜上3层”重排（引脚编号未变） */
#define		X00							!PEin(4)	//3层加热过载
#define		X01							!PEin(5)	//1层启动
#define		X02							!PEin(6)	//1层停止
#define		X03							!PCin(13)	//2层启动
#define		X04							!PCin(14)	//2层停止
#define		X05							!PCin(15)	//3层启动
#define		X06							!PCin(0)	//3层停止
#define		X07							!PCin(1)	//1层关门限位
#define		X10							!PCin(2)	//2层关门限位
#define		X11							!PCin(3)	//3层关门限位
#define		X12							!PAin(0)	//1层热风机过载
#define		X13							!PAin(1)	//2层热风机过载
#define		X14							!PAin(2)	//3层热风机过载
#define		X15							!PCin(4)    //*1层已上电
#define		X16							!PCin(5)	//*2层已上电
#define		X17							!PBin(0)	//*3层已上电

#define		X20							!PBin(1)    //1层降温口关限位
#define		X21							!PEin(7)	//1层降温口开限位
#define		X22							!PEin(8) 	//2层降温口关限位
#define		X23							!PEin(9)    //2层降温口开限位
#define		X24							!PEin(10)	//3层降温口关限位
#define		X25							!PEin(11)	//3层降温口开限位
#define		X26							!PEin(12)	//1层加热过载
#define		X27							!PEin(13)	//2层加热过载

/* ---------------- 新增逻辑：降温口 / 加热保护 别名 ---------------- */
#define		DMP1_OPEN_LIM		X21			//1层降温口开限位
#define		DMP1_CLOSE_LIM	X20			//1层降温口关限位
#define		DMP2_OPEN_LIM		X23			//2层降温口开限位
#define		DMP2_CLOSE_LIM	X22			//2层降温口关限位
#define		DMP3_OPEN_LIM		X25			//3层降温口开限位
#define		DMP3_CLOSE_LIM	X24			//3层降温口关限位

#define		HEAT1_OL				X26			//1层加热过载
#define		HEAT2_OL				X27			//2层加热过载
#define		HEAT3_OL				X00			//3层加热过载

#define		LAYER1_POWERED	X15			//1层已上电（1=已上电，0=未上电/急停断电）
#define		LAYER2_POWERED	X16			//2层已上电（1=已上电，0=未上电/急停断电）
#define		LAYER3_POWERED	X17			//3层已上电（1=已上电，0=未上电/急停断电）


#define		Read_Y00				PEin(3)
#define		Read_Y01				PEin(2)
#define		Read_Y02				PEin(1)
#define		Read_Y03				PEin(0)
#define		Read_Y04				PBin(9)
#define		Read_Y05				PBin(8)
#define		Read_Y06				PBin(7)
#define		Read_Y07				PBin(6)
#define		Read_Y10				PBin(5)
#define		Read_Y11				PDin(7)
#define		Read_Y12				PDin(6)
#define		Read_Y13				PDin(5)
#define		Read_Y14				PDin(4)
#define		Read_Y15				PDin(3)
#define		Read_Y16				PDin(2)
#define		Read_Y17				PDin(1)
#define		Read_Y20				PDin(0)
#define		Read_Y21				PCin(12)
#define		Read_Y22				PCin(11)
#define		Read_Y23				PCin(10)
#define		Read_Y30				PAin(11)
#define		Read_Y31				PDin(15)	
#define		Read_Y32				PDin(14)	
#define		Read_Y33				PDin(13)	
#define		Read_Y34				PDin(12)	
#define		Read_Y35				PBin(14)
#define		Read_Y36				PBin(13)
#define		Read_Y37				PBin(12)

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define Y01_Pin GPIO_PIN_2
#define Y01_GPIO_Port GPIOE
#define Y00_Pin GPIO_PIN_3
#define Y00_GPIO_Port GPIOE
#define X00_Pin GPIO_PIN_4
#define X00_GPIO_Port GPIOE
#define X01_Pin GPIO_PIN_5
#define X01_GPIO_Port GPIOE
#define X02_Pin GPIO_PIN_6
#define X02_GPIO_Port GPIOE
#define X03_Pin GPIO_PIN_13
#define X03_GPIO_Port GPIOC
#define X04_Pin GPIO_PIN_14
#define X04_GPIO_Port GPIOC
#define X05_Pin GPIO_PIN_15
#define X05_GPIO_Port GPIOC
#define X06_Pin GPIO_PIN_0
#define X06_GPIO_Port GPIOC
#define X07_Pin GPIO_PIN_1
#define X07_GPIO_Port GPIOC
#define X10_Pin GPIO_PIN_2
#define X10_GPIO_Port GPIOC
#define X11_Pin GPIO_PIN_3
#define X11_GPIO_Port GPIOC
#define X12_Pin GPIO_PIN_0
#define X12_GPIO_Port GPIOA
#define X13_Pin GPIO_PIN_1
#define X13_GPIO_Port GPIOA
#define X14_Pin GPIO_PIN_2
#define X14_GPIO_Port GPIOA
#define DRDY_Pin GPIO_PIN_3
#define DRDY_GPIO_Port GPIOA
#define SPI_NSS_Pin GPIO_PIN_4
#define SPI_NSS_GPIO_Port GPIOA
#define X15_Pin GPIO_PIN_4
#define X15_GPIO_Port GPIOC
#define X16_Pin GPIO_PIN_5
#define X16_GPIO_Port GPIOC
#define X17_Pin GPIO_PIN_0
#define X17_GPIO_Port GPIOB
#define X20_Pin GPIO_PIN_1
#define X20_GPIO_Port GPIOB
#define BOOT1_Pin GPIO_PIN_2
#define BOOT1_GPIO_Port GPIOB
#define X21_Pin GPIO_PIN_7
#define X21_GPIO_Port GPIOE
#define X22_Pin GPIO_PIN_8
#define X22_GPIO_Port GPIOE
#define X23_Pin GPIO_PIN_9
#define X23_GPIO_Port GPIOE
#define X24_Pin GPIO_PIN_10
#define X24_GPIO_Port GPIOE
#define X25_Pin GPIO_PIN_11
#define X25_GPIO_Port GPIOE
#define X26_Pin GPIO_PIN_12
#define X26_GPIO_Port GPIOE
#define X27_Pin GPIO_PIN_13
#define X27_GPIO_Port GPIOE
#define S1_Pin GPIO_PIN_14
#define S1_GPIO_Port GPIOE
#define S0_Pin GPIO_PIN_15
#define S0_GPIO_Port GPIOE
#define Y37_Pin GPIO_PIN_12
#define Y37_GPIO_Port GPIOB
#define Y36_Pin GPIO_PIN_13
#define Y36_GPIO_Port GPIOB
#define Y35_Pin GPIO_PIN_14
#define Y35_GPIO_Port GPIOB
#define RE2_Pin GPIO_PIN_15
#define RE2_GPIO_Port GPIOB
#define LEDG_Pin GPIO_PIN_10
#define LEDG_GPIO_Port GPIOD
#define LEDR_Pin GPIO_PIN_11
#define LEDR_GPIO_Port GPIOD
#define Y34_Pin GPIO_PIN_12
#define Y34_GPIO_Port GPIOD
#define Y33_Pin GPIO_PIN_13
#define Y33_GPIO_Port GPIOD
#define Y32_Pin GPIO_PIN_14
#define Y32_GPIO_Port GPIOD
#define Y31_Pin GPIO_PIN_15
#define Y31_GPIO_Port GPIOD
#define RE1_Pin GPIO_PIN_8
#define RE1_GPIO_Port GPIOA
#define Y30_Pin GPIO_PIN_11
#define Y30_GPIO_Port GPIOA
#define EAB_Pin GPIO_PIN_12
#define EAB_GPIO_Port GPIOA
#define Y23_Pin GPIO_PIN_10
#define Y23_GPIO_Port GPIOC
#define Y22_Pin GPIO_PIN_11
#define Y22_GPIO_Port GPIOC
#define Y21_Pin GPIO_PIN_12
#define Y21_GPIO_Port GPIOC
#define Y20_Pin GPIO_PIN_0
#define Y20_GPIO_Port GPIOD
#define Y17_Pin GPIO_PIN_1
#define Y17_GPIO_Port GPIOD
#define Y16_Pin GPIO_PIN_2
#define Y16_GPIO_Port GPIOD
#define Y15_Pin GPIO_PIN_3
#define Y15_GPIO_Port GPIOD
#define Y14_Pin GPIO_PIN_4
#define Y14_GPIO_Port GPIOD
#define Y13_Pin GPIO_PIN_5
#define Y13_GPIO_Port GPIOD
#define Y12_Pin GPIO_PIN_6
#define Y12_GPIO_Port GPIOD
#define Y11_Pin GPIO_PIN_7
#define Y11_GPIO_Port GPIOD
#define Y10_Pin GPIO_PIN_5
#define Y10_GPIO_Port GPIOB
#define Y07_Pin GPIO_PIN_6
#define Y07_GPIO_Port GPIOB
#define Y06_Pin GPIO_PIN_7
#define Y06_GPIO_Port GPIOB
#define Y05_Pin GPIO_PIN_8
#define Y05_GPIO_Port GPIOB
#define Y04_Pin GPIO_PIN_9
#define Y04_GPIO_Port GPIOB
#define Y03_Pin GPIO_PIN_0
#define Y03_GPIO_Port GPIOE
#define Y02_Pin GPIO_PIN_1
#define Y02_GPIO_Port GPIOE

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
