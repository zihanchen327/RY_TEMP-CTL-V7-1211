#include "IIC.h"

uint8_t IIC_24C_Write[250];
uint8_t IIC_24C_Read[250];

/***********************************************************************************************
 * ??    ??: I2C_delay(uint16_t cnt)
 * ??    ??: ?????????
 * ??????: uint16_t cnt
 * ???????: ??
***********************************************************************************************/

inline void I2C_delay(uint16_t cnt)
{	
	while(cnt) 
	{ 
		cnt--; 
	} 
}

/***********************************************************************************************
 * ??    ??: I2C_Start(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt)
 * ??    ??: ???¦Ë
 * ??????: vulong_t *SDA
						vulong_t *SCL
						vulong_t *Read_SDA
						uint16_t cnt
 * ???????: ??
***********************************************************************************************/

ErrorStatus I2C_Start(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt)
{
	*SDA = 1;
	I2C_delay(cnt);
	*SCL = 1;
	I2C_delay(cnt);
	if(!*Read_SDA)  return ERROR;	   	//SDA??????????????,???
	*SDA = 0;
	I2C_delay(cnt);
	if(*Read_SDA)   return ERROR;			//SDA????????????????,???
	*SCL = 0;
	I2C_delay(cnt);
	return SUCCESS;
}

/***********************************************************************************************
 * ??    ??: I2C_Stop(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt)
 * ??    ??: ??¦Ë
 * ??????: vulong_t *SDA
						vulong_t *SCL
						vulong_t *Read_SDA
						uint16_t cnt
 * ???????: ??
***********************************************************************************************/

void I2C_Stop(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt)
{
	*SCL = 0;
	I2C_delay(cnt);
	*SDA = 0;
	I2C_delay(cnt);
	*SCL = 1;
	I2C_delay(cnt);
	*SDA = 1;
	I2C_delay(cnt);
}

/***********************************************************************************************
 * ??    ??: I2C_Ack(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt)
 * ??    ??: ???¦Ë
 * ??????: vulong_t *SDA
						vulong_t *SCL
						vulong_t *Read_SDA
						uint16_t cnt
 * ???????: ??
***********************************************************************************************/

void I2C_Ack(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt)
{	
		*SCL = 0;
		I2C_delay(cnt);
		*SDA = 0;
		I2C_delay(cnt);
		*SCL = 1;
		I2C_delay(cnt);
		*SCL = 0;;
		I2C_delay(cnt);
		*SDA = 0;
		I2C_delay(cnt);
}

/***********************************************************************************************
 * ??    ??: I2C_NoAck(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt)
 * ??    ??: ?????¦Ë
 * ??????: vulong_t *SDA
						vulong_t *SCL
						vulong_t *Read_SDA
						uint16_t cnt
 * ???????: ??
***********************************************************************************************/

void I2C_NoAck(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt)
{	
		*SCL = 0;
		I2C_delay(cnt);
		*SDA = 1;
		I2C_delay(cnt);
		*SCL = 1;
		I2C_delay(cnt);
		*SCL = 0;
		I2C_delay(cnt);
		*SDA = 0;
		I2C_delay(cnt);
}

/***********************************************************************************************
 * ??    ??: I2C_WaitAck(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt) 
 * ??    ??: ??????¦Ë
 * ??????: vulong_t *SDA
						vulong_t *SCL
						vulong_t *Read_SDA
						uint16_t cnt
 * ???????: ??
***********************************************************************************************/

ErrorStatus I2C_WaitAck(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt) 	
{
		*SCL = 0;
		I2C_delay(cnt);
		*SDA = 1; 		
		I2C_delay(cnt);
		*SCL = 1;
		I2C_delay(cnt); 		
		if(*Read_SDA)
		{
			*SCL = 0;
			I2C_delay(cnt);
			*SDA = 0;
			I2C_delay(cnt);
			return ERROR;
		}
		*SCL = 0;
		I2C_delay(cnt);
		*SDA = 0;
		I2C_delay(cnt);
		return SUCCESS;
}

/***********************************************************************************************
 * ??    ??: I2C_SendByte(uint8_t SendByte,vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt)
 * ??    ??: ???? ??????¦Ë????¦Ë
 * ??????: u8 SendByte            ?????????
						vulong_t *SDA
						vulong_t *SCL
						vulong_t *Read_SDA
						uint16_t cnt
 * ???????: ??
***********************************************************************************************/

void I2C_SendByte(uint8_t SendByte,vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt)
{
	uint8_t i=8;
		*SCL = 0;
		I2C_delay(cnt);
		while(i--)
		{
			if(SendByte&0x80)
			{
				*SDA = 1; 
			} 
			else
			{ 
				*SDA = 0;
			}
			I2C_delay(cnt);
			*SCL = 1;
			I2C_delay(cnt);		  
			SendByte<<=1;
			*SCL = 0;
			I2C_delay(cnt);
		}
		*SDA = 0;
		I2C_delay(cnt);
}

/***********************************************************************************************
 * ??    ??: I2C_ReceiveByte(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt)
 * ??    ??: ???? ??????¦Ë????¦Ë
 * ??????:	vulong_t *SDA
 * 					vulong_t *SCL
 * 					vulong_t *Read_SDA
 * 					uint16_t cnt
 * ???????:	??
***********************************************************************************************/

uint8_t I2C_ReceiveByte(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt)
{ 
    uint8_t i=8;
    uint8_t ReceiveByte=0;
		*SCL = 0;
		I2C_delay(cnt);
		*SDA = 1;
		I2C_delay(cnt);							
		while(i--)
		{
			*SCL = 1; 			  
			I2C_delay(cnt);
			ReceiveByte<<=1; 
			if(*Read_SDA)
			{
				ReceiveByte|=0x01;
			}			
			*SCL = 0;
			I2C_delay(cnt);
		}
		*SDA = 0;
		I2C_delay(cnt);	
		return ReceiveByte;
}

/***********************************************************************************************
 * ??    ??: I2C_WriteLengthByte(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt,uint8_t *DATA,uint8_t Length)
 * ??    ??: I2C§Õ?????(?????)
 * ??????:	vulong_t *SDA
						vulong_t *SCL
						vulong_t *Read_SDA
						uint16_t cnt,uint8_t *DATA
						uint8_t Length
 * ???????: ??
***********************************************************************************************/

ErrorStatus I2C_WriteLengthByte(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt,uint8_t *WDATA,uint8_t Length)
{
	uint8_t i=0;
	if(I2C_Start(SDA,SCL,Read_SDA,cnt) == SUCCESS)
	{
		for(i=0;i<Length;i++)
		{
			I2C_SendByte(*(WDATA++),SDA,SCL,Read_SDA,cnt);
			if(ERROR == I2C_WaitAck(SDA,SCL,Read_SDA,cnt) ) {	return ERROR;	}
		}
		I2C_Stop(SDA,SCL,Read_SDA,cnt);
		HAL_Delay(1);
		return SUCCESS;
	}
	else
	{
		return ERROR;
	}
}

/***********************************************************************************************
 * ??    ??: I2C_SendLenByte(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt,uint8_t *DATA,uint8_t Length)
 * ??    ??: I2C§Õ?????(?????)
 * ??????:	vulong_t *SDA
						vulong_t *SCL
						vulong_t *Read_SDA
						uint16_t cnt,uint8_t *DATA
						uint8_t Length
 * ???????: ??
***********************************************************************************************/

ErrorStatus I2C_SendLenByte(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt,uint8_t *WDATA,uint8_t Length)
{
	uint8_t i=0;
	for(i=0;i<Length;i++)
	{
		I2C_SendByte(*(WDATA++),SDA,SCL,Read_SDA,cnt);
		if(ERROR == I2C_WaitAck(SDA,SCL,Read_SDA,cnt) ) {	return ERROR;	}
	}
	return SUCCESS;
}

/***********************************************************************************************
 * ??    ??: I2C_SendLenByte(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt,uint8_t *DATA,uint8_t Length)
 * ??    ??: I2C§Õ?????(?????)
 * ??????:	vulong_t *SDA
						vulong_t *SCL
						vulong_t *Read_SDA
						uint16_t cnt,uint8_t *DATA
						uint8_t Length
 * ???????: ??
***********************************************************************************************/

ErrorStatus I2C_SendOneByte(uint8_t WDATA,vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt)
{
	I2C_SendByte(WDATA,SDA,SCL,Read_SDA,cnt);
	if(ERROR == I2C_WaitAck(SDA,SCL,Read_SDA,cnt) ) {	return ERROR;	}
	return SUCCESS;
}

 /***********************************************************************************************
 * ??    ??: I2C_ReadLenByte(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt,uint8_t *DATA,uint8_t Length)
 * ??    ??: I2C???????(?????)
 * ??????:	vulong_t *SDA
						vulong_t *SCL
						vulong_t *Read_SDA
						uint16_t cnt,uint8_t *RDATA
						uint8_t Length
 * ???????: ??
 ***********************************************************************************************/

ErrorStatus I2C_ReadLenByte(vulong_t *SDA,vulong_t *SCL,vulong_t *Read_SDA,uint16_t cnt,uint8_t* RDATA,uint32_t Length)
{
	uint8_t i=0;	
//		if(I2C_Start(SDA,SCL,Read_SDA,cnt) == SUCCESS)
//		{
////			I2C_SendByte(ADDR,SDA,SCL,Read_SDA,cnt);
////			I2C_SendLenByte(SDA,SCL,Read_SDA,cnt,WDATA,WLength);
//			if(SUCCESS == I2C_SendLenByte(SDA,SCL,Read_SDA,cnt,WDATA,WLength)) {	return ERROR;	}	 
			for(i=0;i<Length;i++)
			{
				*(RDATA++) = I2C_ReceiveByte(SDA,SCL,Read_SDA,cnt);
				if(ERROR == I2C_WaitAck(SDA,SCL,Read_SDA,cnt) ) {	return ERROR;	}
			}
			I2C_NoAck(SDA,SCL,Read_SDA,cnt);
			I2C_Stop(SDA,SCL,Read_SDA,cnt);
			HAL_Delay(1);
			return SUCCESS;
//		}
//		else
//		{
//			return ERROR;
//		}
}

/***********************************************************************************************
  * ??    ??: Write24Cxx()
  * ??    ??: I2C§Õ?????(?????)
  * ??????:  uint8_t*	Buff,			//??????????
							uint32_t	  NByte,			//?§Õ????????
							uint8_t	  DevAddr,		//???????????????????????
							uint32_t	  WordAddr,		//??????????????
							uint8_t	  Device			//???????????????_24Cxx_
  * ???????: ??
***********************************************************************************************/

ErrorStatus Write24Cxx(uint8_t*	Buff,	uint32_t NByte,uint8_t DevAddr,uint32_t WordAddr,uint8_t Device)
{
	vulong_t  *IIC_24C_SDA = &IIC_SDA,*IIC_24C_SCL = &IIC_SCL,*IIC_24C_ReadSDA = &IIC_Read_SDA;
	uint8_t PageSize[10] = {8, 8, 16, 16, 16, 32, 32, 64, 64, 128};//???????????????§³
	uint8_t i,Index=0;
	while(NByte > 0)       			//?§Ø??§Õ???????????????????0(???????0??????§Ô???)
	{	
		switch(Device)  //?§Ø???????????
		{
			case _24C04_ :
				 DevAddr &= 0xFC;
				 DevAddr |= (unsigned char)(0x02 & (WordAddr >> 7));
				 break;
			case _24C08_ :
				 DevAddr &= 0xF8;
				 DevAddr |= (unsigned char)(0x06 & (WordAddr >> 7));
				 break;
			case _24C16_:
				 DevAddr &= 0xF0;
				 DevAddr |= (unsigned char)(0x0E & (WordAddr >> 7));
				 break;
			default:
					break;
		}
		DevAddr &= 0xFE;										//Write//????§Õ????
		IIC_24C_Write[Index++] = DevAddr;  
		if(Device > _24C16_)                          	//???????_24c16_???????????¦Ë?????
		{
			IIC_24C_Write[Index++] = (uint8_t)(WordAddr >> 8);	//????8¦Ë???????????
		}
		IIC_24C_Write[Index++] = (uint8_t)(0x00FF & WordAddr);
		if(NByte > PageSize[Device])				 //§Õ??????????????????§³??????§Ô?????????else
		{	
			for(i=PageSize[Device]; i>0; i--)       //???????????§³?????
			{
				IIC_24C_Write[Index++] = *(Buff++);
			}
			NByte -= PageSize[Device];        //????????????????
			WordAddr += PageSize[Device];
		}
		else                                 //§³?????????§³???§Õ
		{	
			for(; NByte>0; NByte--)         //?????NByte
			{
				IIC_24C_Write[Index++] = *(Buff++);
			}
		}
		if(I2C_WriteLengthByte(IIC_24C_SDA,IIC_24C_SCL,IIC_24C_ReadSDA,IIC_24C_Delay,IIC_24C_Write,Index) != SUCCESS)	return ERROR;
		Index = 0;
		HAL_Delay(20);
	}
	return SUCCESS;
}

/***********************************************************************************************
  * ??    ??: Read24Cxx()
  * ??    ??: I2C???????(?????)
  * ??????:  uint8_t*	Buff,			//??????????
							uint32_t	  NByte,			//???????????
							uint8_t	  DevAddr,		//???????????????????????
							uint32_t	  WordAddr,		//??????????????
							uint8_t	  Device			//???????????????_24Cxx_
  * ???????: ??
***********************************************************************************************/

ErrorStatus Read24Cxx(uint8_t* Buff,	uint32_t NByte,uint8_t DevAddr,uint32_t WordAddr,uint8_t Device)
{
//Generate Control Word,For 24C01~16,Mingle Device Address with Page Addess	
	vulong_t  *IIC_24C_SDA = &IIC_SDA,*IIC_24C_SCL = &IIC_SCL,*IIC_24C_ReadSDA = &IIC_Read_SDA;
	uint16_t cnt = IIC_24C_Delay;
	uint8_t Index=0;
	switch(Device)
	{
		case _24C04_ :
			 DevAddr &= 0xFC;
			 DevAddr |= (unsigned char)(0x02 & (WordAddr >> 7));
			 break;
		case _24C08_ :
			 DevAddr &= 0xF8;
			 DevAddr |= (unsigned char)(0x06 & (WordAddr >> 7));
			 break;
		case _24C16_:
			 DevAddr &= 0xF0;
			 DevAddr |= (unsigned char)(0x0E & (WordAddr >> 7));
			 break;
	}		
	//Dummy Write
	DevAddr &= 0xFE;								//Write
	IIC_24C_Write[Index++] = DevAddr;	
	if(Device > _24C16_)
	{
		IIC_24C_Write[Index++] = (uint8_t)(WordAddr >> 8);
	}
	IIC_24C_Write[Index++] = (uint8_t)(0x00FF & WordAddr);
	I2C_Start(IIC_24C_SDA,IIC_24C_SCL,IIC_24C_ReadSDA,cnt);
	I2C_SendLenByte(IIC_24C_SDA,IIC_24C_SCL,IIC_24C_ReadSDA,cnt,IIC_24C_Write,Index);
	//Read N Bytes
	DevAddr |= 0x01;
	I2C_Start(IIC_24C_SDA,IIC_24C_SCL,IIC_24C_ReadSDA,cnt);
	I2C_SendByte(DevAddr,IIC_24C_SDA,IIC_24C_SCL,IIC_24C_ReadSDA,cnt);								//Control Byte
	if(ERROR == I2C_WaitAck(IIC_24C_SDA,IIC_24C_SCL,IIC_24C_ReadSDA,cnt)) {	return ERROR;	}	 			
	while(NByte > 0)								//Receive N Bytes
	{
		*(Buff++) = I2C_ReceiveByte(IIC_24C_SDA,IIC_24C_SCL,IIC_24C_ReadSDA,cnt);
		NByte--;
		if(NByte > 0) {	I2C_Ack(IIC_24C_SDA,IIC_24C_SCL,IIC_24C_ReadSDA,cnt);	}   //??????????
	}
	I2C_NoAck(IIC_24C_SDA,IIC_24C_SCL,IIC_24C_ReadSDA,cnt);
	I2C_Stop(IIC_24C_SDA,IIC_24C_SCL,IIC_24C_ReadSDA,cnt);           //??
	return SUCCESS;	//Finish Reading           //??????
}








