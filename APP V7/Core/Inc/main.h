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

/* 本文件为 睿音老化柜 V7.0 固件（单温区、5层探头+负载区+双发热管外接485测温板） */
/* IO 定义版本：睿音老化柜接线图 V7.0 */

/* 通道数：睿音老化柜单温区（1路PID同步控制加温1 Y26 与 加温2 Y27）。
   IO.h / APP.h 会在 PID.h 之前被展开，所以必须在这里定义。 */
#define MAX_PID_CHANNEL 1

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

/* 睿音老化柜 V7.0 输出定义（引脚编号与硬件一致）
   Y26(TIM8_CH2)=加温1（左发热管），Y27(TIM8_CH1)=加温2（右发热管） */
#define		Y00							PEout(3)	//备用
#define		Y01							PEout(2)	//KA2 风阀启动（出风口开）
#define		Y02							PEout(1)	//KA3 风阀关闭（出风口关）
#define		Y03							PEout(0)	//KA4 底部推杆关闭（进风口关）
#define		Y04							PBout(9)	//KA5 安全门磁吸1
#define		Y05							PBout(8)	//KA6 安全门磁吸2
#define		Y06							PBout(7)	//KA7 超温排风扇启动
#define		Y07							PBout(6)	//KA8 负载区排风扇启动
#define		Y10							PBout(5)	//KA9 底部推杆打开（进风口开）
#define		Y11							PDout(7)	//K10 循环风机启动
#define		Y12							PDout(6)	//备用
#define		Y13							PDout(5)	//备用
#define		Y14							PDout(4)	//绿灯（上位机控制）
#define		Y15							PDout(3)	//黄灯（上位机控制）
#define		Y16							PDout(2)	//红灯（上位机控制）
#define		Y17							PDout(1)	//报警发生器（上位机控制）
#define		Y20							PDout(0)	//备用
#define		Y21							PCout(12)	//备用
#define		Y22							PCout(11)	//备用
#define		Y23							PCout(10)	//备用

#define		Y30							PAout(11)	//备用
#define		Y31							PDout(15)	//备用
#define		Y32							PDout(14)	//备用
#define		Y33							PDout(13)	//备用
#define		Y34							PDout(12)	//备用
#define		Y35							PBout(14)	//备用
#define		Y36							PBout(13)	//备用
#define		Y37							PBout(12)	//备用

/* ---------------- 睿音 V7.0 输出语义别名 ---------------- */
#define		DAMPER_OPEN_OUT			Y01			//风阀启动（出风口开）
#define		DAMPER_CLOSE_OUT		Y02			//风阀关闭（出风口关）
#define		ACTUATOR_CLOSE_OUT		Y03			//底部推杆关闭（进风口关）
#define		SAFE_LOCK1_OUT			Y04			//安全门磁吸1
#define		SAFE_LOCK2_OUT			Y05			//安全门磁吸2
#define		OT_EXHAUST_FAN_OUT		Y06			//超温排风扇启动
#define		LOAD_EXHAUST_FAN_OUT	Y07			//负载区排风扇启动
#define		ACTUATOR_OPEN_OUT		Y10			//底部推杆打开（进风口开）
#define		CIRC_FAN_OUT			Y11			//循环风机启动



#define		RE1							PAout(8)			//RS485->1
#define		RE2							PBout(15)			//RS485->2

#define		LEDG						PDout(11)			//绿灯
#define		LEDR						PDout(10)			//红灯

#define		IIC_SDA					PBout(11)
#define		IIC_SCL					PBout(10)
#define		IIC_Read_SDA		PBin(11)
#define		IIC_Read_SCL		PBin(10)


/* 睿音老化柜 V7.0 输入定义（引脚编号未变；光耦闭合=1，断开=0）
   X00 急停为常闭触点（闭合=1正常，断开=0触发急停），其余均为常开（闭合=1有效） */
#define		X00							!PEin(4)	//急停（常闭：1=闭合正常，0=断开触发急停）
#define		X01							!PEin(5)	//风阀门开限（常开：1=开到位）
#define		X02							!PEin(6)	//风阀门关限（常开：1=关到位）
#define		X03							!PCin(13)	//备用
#define		X04							!PCin(14)	//备用
#define		X05							!PCin(15)	//KM4 循环风机过载（常开：1=过载）
#define		X06							!PCin(0)	//推杆开到位限位（常开：1=开到位）
#define		X07							!PCin(1)	//推杆关到位限位（常开：1=关到位）
#define		X10							!PCin(2)	//KM2 超温排风扇过载（常开：1=过载）
#define		X11							!PCin(3)	//KM3 负载区超温排风扇过载（常开：1=过载）
#define		X12							!PAin(0)	//KM1 总电接通（常开：1=已接通）
#define		X13							!PAin(1)	//备用
#define		X14							!PAin(2)	//备用
#define		X15							!PCin(4)	//备用
#define		X16							!PCin(5)	//备用
#define		X17							!PBin(0)	//备用

#define		X20							!PBin(1)	//备用
#define		X21							!PEin(7)	//备用
#define		X22							!PEin(8)	//备用
#define		X23							!PEin(9)	//备用
#define		X24							!PEin(10)	//备用
#define		X25							!PEin(11)	//备用
#define		X26							!PEin(12)	//备用
#define		X27							!PEin(13)	//备用


/* ---------------- 睿音 V7.0 输入语义别名 ---------------- */
#define		E_STOP_INPUT			(!X00)		//急停触发（常闭断开：X00==0 时有效=1）
#define		DAMPER_OPEN_LIM			(X01 != 0)	//风阀开限位到位
#define		DAMPER_CLOSE_LIM		(X02 != 0)	//风阀关限位到位
#define		CIRC_FAN_OL				(X05 != 0)	//循环风机过载
#define		ACTUATOR_OPEN_LIM		(X06 != 0)	//底部推杆开到位限位
#define		ACTUATOR_CLOSE_LIM		(X07 != 0)	//底部推杆关到位限位
#define		OT_FAN_OL				(X10 != 0)	//超温排风扇过载
#define		LOAD_FAN_OL				(X11 != 0)	//负载区超温排风扇过载
#define		MAIN_POWER_ON			(X12 != 0)	//总电接通（1=已上电，0=断电）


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
#define		Read_Y37				PBin(12)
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
