#ifndef __MAX31865_H
#define __MAX31865_H

#include "stm32f0xx_hal.h"

// MAX31865 引脚定义 (STM32F030 PA4)
#define MAX31865_CS_PIN GPIO_PIN_4
#define MAX31865_CS_GPIO_PORT GPIOA

// 片选控制
#define MAX31865_CS_LOW()  HAL_GPIO_WritePin(MAX31865_CS_GPIO_PORT, MAX31865_CS_PIN, GPIO_PIN_RESET)
#define MAX31865_CS_HIGH() HAL_GPIO_WritePin(MAX31865_CS_GPIO_PORT, MAX31865_CS_PIN, GPIO_PIN_SET)

// 寄存器地址
#define MAX31865_WRITE_CONF  0x80
#define MAX31865_READ_CONF   0x00
#define MAX31865_READ_RTD_MSB 0x01
#define MAX31865_READ_RTD_LSB 0x02

// 配置参数
#define MAX31865_3WIRE       0x10
#define MAX31865_2WIRE_4WIRE 0x00
#define MAX31865_AUTO_MODE   0x80
#define MAX31865_FAULT_CLEAR 0x02
#define MAX31865_FILT_50HZ   0x00

// 函数声明
void MAX31865_Init(uint8_t type);
uint8_t MAX31865_ReadWriteByte(uint8_t txdata);
uint8_t MAX31865_ReadReg(uint8_t reg);
void MAX31865_WriteReg(uint8_t reg, uint8_t data);
uint16_t MAX31865_ReadRTD(void);
float MAX31865_ReadTemp(void);

#endif

