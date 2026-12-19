/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "i2c.h"
#include "spi.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "RS485.h"
#include "PinIO.h"
#include "RTD_Driver.h"
#include "Application.h"
#include "24C16.h"
#include "PT100_Switch.h"


/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
	uint8_t Local_Addr = 0;
	
  uint32_t LED_CntTime=0;
	uint32_t ReadTemp_CntTime=0;
	uint32_t GetAddr_CntTime=0;
	
	uint16_t ADC_Data=0;
	uint32_t PT100_TempValue;

	
  extern volatile uint8_t Flag_Read_Temp_CMD;	
	extern uint8_t rx_buffer;
	

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void LED_RUN(void);
void GetBoardAddress_3s(void);
void Get_All_Temp(void);
void Get_All_Temp_To_Array(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
/*
 * ============ 娴嬫俯鐗?XC_TEMPT100 V3 ============
 * 鍔熻兘: 8閫氶亾PT100娓╁害閲囬泦  RS485鎬荤嚎浠庢満
 * USART2 鈫?RS485鎬荤嚎 (杩炴帴涓绘帶鏉跨殑USART1)
 * RS485鍦板潃: 4浣嶆嫧鐮丄DD1/ADD2/ADD3/ADD4 (0~15)
 * 鍦板潃杩囨护: (甯у湴鍧€ & 0x0F) == 鏈満鎷ㄧ爜鍦板潃
 * 涓诲姩涓婃姤鍛戒护: 0x01 鈫?杩斿洖8閫氶亾娓╁害鏁版嵁(21瀛楄妭甯?
 * ===============================================
 */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */
	RTD_Driver_Init();
//	MAX31865_Init(0);
  Local_Addr = GetBoardAddress();
	PT100_Channel_Init();
	HAL_UART_Receive_IT(&huart2, &rx_buffer, 1);
	EEPROM_Load_Calib();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)		//锟斤拷循锟斤拷
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
//		HAL_IWDG_Refresh(&hiwdg);
		LED_RUN();
		GetBoardAddress_3s();
		
	  if(Get_ADD1 == GPIO_PIN_SET) SetLed(1,1);
			else SetLed(1,0);
    if(Get_ADD2 == GPIO_PIN_SET) SetLed(2,1);
			else SetLed(2,0);
//    if(Get_ADD3 == GPIO_PIN_RESET) SetLed(3,1);
//			else SetLed(3,0);
//    if(Get_ADD4 == GPIO_PIN_RESET) SetLed(4,1);
//			else SetLed(4,0);
		
		Application();
    if(RX_Receive_State == 1)
    {
        System_Command();
        RX_Receive_State = 0;
//			HAL_GPIO_TogglePin(C_P_OUT3_GPIO_Port,C_P_OUT3_Pin);
    }
		
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSE;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USART1|RCC_PERIPHCLK_I2C1;
  PeriphClkInit.Usart1ClockSelection = RCC_USART1CLKSOURCE_PCLK1;
  PeriphClkInit.I2c1ClockSelection = RCC_I2C1CLKSOURCE_HSI;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

void LED_RUN()
{
		if((uwTick-LED_CntTime)>=500)
		{
			HAL_GPIO_TogglePin(LED1_GPIO_Port,LED1_Pin);
			LED_CntTime = uwTick;
		}
}

void GetBoardAddress_3s()
{
		if((uwTick-GetAddr_CntTime)>=3000)
		{
			Local_Addr = GetBoardAddress();
			GetAddr_CntTime = uwTick;
		}
}


/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
