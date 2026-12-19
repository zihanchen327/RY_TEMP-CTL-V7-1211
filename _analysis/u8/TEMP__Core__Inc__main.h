/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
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

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f0xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */





/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

void LED_RUN(void);
void GetBoardAddress_3s(void);

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define LED1_Pin GPIO_PIN_13
#define LED1_GPIO_Port GPIOC
#define DE_485_Pin GPIO_PIN_0
#define DE_485_GPIO_Port GPIOA
#define SPI_NSS_Pin GPIO_PIN_4
#define SPI_NSS_GPIO_Port GPIOA
#define DRDY_Pin GPIO_PIN_0
#define DRDY_GPIO_Port GPIOB
#define DRDY_EXTI_IRQn EXTI0_1_IRQn
#define EN_MUX1_Pin GPIO_PIN_1
#define EN_MUX1_GPIO_Port GPIOB
#define EN_MUX2_Pin GPIO_PIN_2
#define EN_MUX2_GPIO_Port GPIOB
#define S0_Pin GPIO_PIN_10
#define S0_GPIO_Port GPIOB
#define S1_Pin GPIO_PIN_11
#define S1_GPIO_Port GPIOB
#define C_P_IN1_Pin GPIO_PIN_12
#define C_P_IN1_GPIO_Port GPIOB
#define C_P_IN2_Pin GPIO_PIN_13
#define C_P_IN2_GPIO_Port GPIOB
#define C_P_IN3_Pin GPIO_PIN_14
#define C_P_IN3_GPIO_Port GPIOB
#define C_P_IN4_Pin GPIO_PIN_15
#define C_P_IN4_GPIO_Port GPIOB
#define C_P_OUT4_Pin GPIO_PIN_11
#define C_P_OUT4_GPIO_Port GPIOA
#define C_P_OUT3_Pin GPIO_PIN_12
#define C_P_OUT3_GPIO_Port GPIOA
#define C_P_OUT2_Pin GPIO_PIN_6
#define C_P_OUT2_GPIO_Port GPIOF
#define C_P_OUT1_Pin GPIO_PIN_7
#define C_P_OUT1_GPIO_Port GPIOF
#define ADD1_Pin GPIO_PIN_4
#define ADD1_GPIO_Port GPIOB
#define ADD2_Pin GPIO_PIN_5
#define ADD2_GPIO_Port GPIOB
#define ADD3_Pin GPIO_PIN_6
#define ADD3_GPIO_Port GPIOB
#define ADD4_Pin GPIO_PIN_7
#define ADD4_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
