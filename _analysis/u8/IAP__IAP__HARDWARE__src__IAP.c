#include "IAP.h"


char	ModuleDescriptor[]="Temp_IAP:V0.0 (%s %s)";
iapfun RunApp; 
extern void    FLASH_PageErase(uint32_t PageAddress);
uint8_t IAP_UART_TimeOut = 0;

/***********************************************************************************************
 * 版本记录
 * V0.0 首版





***********************************************************************************************/


/***********************************************************************************************
 * 名    称: IAP_Command()
 * 功    能: IAP接收处理
 * 入口参数: 无
 * 出口参数: 无
***********************************************************************************************/

void IAP_Command(void)
{
	uint8_t	TempBuffer[200];
	char     *StrBuf = (char *)TempBuffer;
	uint16_t DataLength = 0;
	DataLength = (IAP_RX_Buffer[2]<<8 & 0xFF00) | IAP_RX_Buffer[3];
	uint16_t Status[1] = {0};
	uint32_t Addr;
	switch(IAP_RX_Buffer[4])
	{
		case Info_Query:
			sprintf(StrBuf,ModuleDescriptor,__DATE__,__TIME__);				
			Return_DataFrame(&huart3,(uint8_t*)StrBuf,strlen(StrBuf));
			break;

		case Write_IAP_Flash:
			if(IAP_Write_Appbin(FLASH_APP1_ADDR + IAP_RX_Buffer[5] * 2048,&IAP_RX_Buffer[6],DataLength-7) == 0)	Return_OperateState(&huart3,RESPONSE_OperationSuccess);
			else Return_OperateState(&huart3,RESPONSE_OperationFail);
			break;	
		
		case Set_IAP_Status:
			if(IAP_Write_Appbin(FLASH_APP1_Status,&IAP_RX_Buffer[5],1) == 0)	
			{
				Return_OperateState(&huart3,RESPONSE_OperationSuccess);
				Status[0] = IAP_RX_Buffer[5]<<8;
				Status[0] += IAP_RX_Buffer[6];
				if(Status[0] == 1) 
				{					
					IAP_Load_APP(FLASH_APP1_ADDR);
				}
			}
			else Return_OperateState(&huart3,RESPONSE_OperationFail);
			break;

		case Read_IAP_Status:
			Status[0] = Read_FLASH_Flag(FLASH_APP1_Status);
			Return_DataFrame(&huart3,(uint8_t*)Status,2);
			break;	
		
		case Read_IAP_Flash:
			Addr = IAP_RX_Buffer[5]<<24;
			Addr += IAP_RX_Buffer[6]<<16;		
			Addr += IAP_RX_Buffer[7]<<8;				
			Addr += IAP_RX_Buffer[8];			
			Read_FLASH_Data(TempBuffer,IAP_RX_Buffer[9],Addr);
			Return_DataFrame(&huart3,TempBuffer,IAP_RX_Buffer[9]);
			break;
		
		default :
			Return_OperateState(&huart3,RESPONSE_VoidCommand);
			break;
	}
}

/***********************************************************************************************
 * 名    称: IAP_Write_Appbin()
 * 功    能: Flash内容写入
 * 入口参数: uint32_t WriteAddr
 * 					uint8_t *pBuffer
 * 					uint32_t NumToWrite
 * 出口参数: 无
***********************************************************************************************/

uint8_t IAP_Write_Appbin(uint32_t WriteAddr,uint8_t *pBuffer,uint32_t NumToWrite)
{
	uint32_t i = 0;
	uint16_t Data;
	uint8_t Status = 1;
	if (WriteAddr < STM32_FLASH_BASE || (WriteAddr >= (STM32_FLASH_BASE + 1024 * STM32_FLASH_SIZE)))	return Status;				
	if(WriteAddr % STM_SECTOR_SIZE)	return Status;
	/*开始写入*/
	HAL_FLASH_Unlock();	//解锁
	FLASH_PageErase(WriteAddr);
	FLASH_WaitForLastOperation(100);            	//等待上次操作完成
	CLEAR_BIT(FLASH->CR, FLASH_CR_PER);//不加无法写入
	
	for(i = 0; i < NumToWrite; i += 2)
	{
		Data  = (uint16_t)pBuffer[i + 1] << 8;
		Data |= (uint16_t)pBuffer[i];
		if(HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD,WriteAddr,Data) != HAL_OK) return Status;
		WriteAddr += 2;
	}
	Status = 0;
	HAL_FLASH_Lock(); //上锁
	return Status;
}

/***********************************************************************************************
 * 名    称: IAP_Load_APP()
 * 功    能: 跳转到APP运行
 * 入口参数: uint32_t appxaddr
 * 出口参数: 无
***********************************************************************************************/

void IAP_Load_APP(uint32_t appxaddr)
{
	unsigned char i = 0;
	if(((*(vu32_t*)appxaddr)&0x2FFE0000)==0x20000000)	//检查栈顶地址是否合法
	{  
		RunApp = (iapfun)*(vu32_t*)(appxaddr+4);  //首地址是MSP，地址+4是复位中断服务程序地址 
		__set_PRIMASK(1); 	 // 关闭全局中断 			 
		/* 关闭滴答定时器，复位到默认值 */
		SysTick->CTRL = 0;
		SysTick->LOAD = 0;
		SysTick->VAL = 0;		
		HAL_RCC_DeInit();		// 设置所有时钟到默认状态 
		/* 关闭所有中断，清除所有中断挂起标志 */  
		for (i = 0; i < 8; i++)
		{
			NVIC->ICER[i]=0xFFFFFFFF;
			NVIC->ICPR[i]=0xFFFFFFFF;
		}		
		__set_PRIMASK(0);		// 使能全局中断 
		__set_CONTROL(0);		// 在RTOS工程，这条语句很重要，设置为特权级模式，使用MSP指针
		
		MSR_MSP(*(vu32_t*)appxaddr);
		RunApp();									//跳转到APP.	
	}
}

/***********************************************************************************************
 * 名    称: MSR_MSP()
 * 功    能: 初始化APP堆栈指针(用户代码区的第一个字用于存放栈顶地址)
 * 入口参数: 无
 * 出口参数: 无
***********************************************************************************************/

__asm void MSR_MSP(uint32_t addr) 
{
    MSR MSP, r0 			//set Main Stack value
    BX r14
}

/***********************************************************************************************
 * 名    称: RunLED()
 * 功    能: LED运行
 * 入口参数: 无
 * 出口参数: 无
***********************************************************************************************/

void RunLED()
{
	static uint32_t CntTime = 0;
	if((uwTick - CntTime) >=150)
	{
		HAL_GPIO_TogglePin(LEDR_GPIO_Port,LEDR_Pin);
		CntTime = uwTick;
	}
}

void TIM4_Global_Interrupt(void)
{
	__HAL_TIM_CLEAR_IT(&htim4, TIM_IT_UPDATE);
	if(IAP_UART_TimeOut>0) IAP_UART_TimeOut--;	

}

/***********************************************************************************************
 * 名    称: Read_FLASH_Flag()
 * 功    能: 读取Flash数据
 * 入口参数: uint32_t Addr
 * 出口参数: 无
***********************************************************************************************/

uint16_t Read_FLASH_Flag(uint32_t Addr)
{
	return *(vu16_t*)Addr;
}

/***********************************************************************************************
 * 名    称: Read_FLASH_Flag()
 * 功    能: 读取Flash数据
 * 入口参数: uint32_t Addr
 * 出口参数: 无
***********************************************************************************************/

void Read_FLASH_Data(uint8_t* Data,uint8_t Length,uint32_t Addr)
{
	uint8_t i = 0;
	uint16_t SData = 0;
	for(i = 0;i<Length;i += 2)
	{
		SData = Read_FLASH_Flag(Addr);
		Data[i] = SData;
		Data[i+1] = SData>>8;		
		Addr += 2;		
	}
}
