#include "Application.h"
#include "RS485.h"
#include "PT100_Switch.h"
#include "RTD_Driver.h"
#include "usart.h"
#include <stdio.h>
#include <string.h>
#include "24C16.h"


uint8_t RX_Receive_State = 0;                	// 涓插彛鎺ユ敹瀹屾垚鏍囪
uint8_t SYS_UART_TimeOut = 0;                	// 涓插彛鎺ユ敹瓒呮椂璁℃暟鍣?uint8_t SYS_RX_Data[100] = {0};              	// 涓插彛鎺ユ敹缂撳啿鍖?



extern volatile uint8_t Flag_Read_Temp_CMD;	       //娴嬫俯鐗堣鍒扮殑褰撳墠鎸囦护
static uint8_t Enable_Scan_Array = 1;              //

static uint8_t  Channel_x_To_Read = 0;             // 褰撳墠鎵弿鐨勯€氶亾
static uint8_t scan_state = 0;                     // 鐘舵€佹満姝ラ鏍囧織

uint16_t Temp_Array[8] = {0};				//娓╁害鏁扮粍
uint8_t Fault_Status[8]={0};								//閿欒鏁扮粍


// 鎺ユ敹鐘舵€佹満鏋氫妇
typedef enum {
    S_WAIT_HEAD = 0,
	  S_WAIT_LEN,
    S_WAIT_ADDR,
    S_WAIT_CMD,
    S_WAIT_DATA,
    S_WAIT_SUM
} RS485_State_e;

static RS485_State_e rx_state = S_WAIT_HEAD;  //鐘舵€佹満鐘舵€?static uint8_t rx_cmd = 0;   									//rx_data
extern uint16_t Temp_Array[8]; 							//娓╁害鏁版嵁鏁扮粍
extern uint8_t Local_Addr ;									//鏈満鍦板潃
volatile uint8_t Flag_Read_Temp_CMD = 0;			//鎺ユ敹鐨勬寚浠ょ爜



/***********************************************************************************************
 * 鍚?   绉? System_Command()
 * 鍔?   鑳? 绯荤粺鎺ユ敹澶勭悊
 * 鍏ュ彛鍙傛暟: 鏃? * 鍑哄彛鍙傛暟: 鏃?***********************************************************************************************/

 void System_Command(void)
{
// 灞€閮ㄥ彉閲忕粺涓€瀹氫箟
  uint8_t  cmd = SYS_RX_Data[3];
	uint8_t  ch = 0;
	uint16_t target = 0;

	if((SYS_RX_Data[2]&0x0F) == Local_Addr)		//鍒ゆ柇鍦板潃
	{
		HAL_GPIO_TogglePin(C_P_OUT3_GPIO_Port,C_P_OUT3_Pin);
		switch(cmd)
		{
			//璇绘俯搴?			case 0x01:
					// Temp_Array 鏄噰闆嗙殑娴嬫俯鐗堟暟鎹?					Send_All_Temp_Array_HEX(Temp_Array);
			break;
//			case 0x05://鏍″噯
//			
//			ch 		= SYS_RX_Data[4];
//			target = SYS_RX_Data[5]<< 8 | (SYS_RX_Data[6] );
//			if (ch < 8 && Temp_Array[ch] > 0)
//			{
//					CalibOffset[ch] = (int16_t)target - (int16_t)Temp_Array[ch] + CalibOffset[ch];
//					Send_All_Calib_HEX(CalibOffset);				
//			}
//			break;
//			case 0x06://淇濆瓨鏍″噯鏁版嵁
//					EEPROM_Save_Calib();
//					Send_All_Calib_HEX(CalibOffset);				
//			break;		
			
			default :

			break;			
		}
	}
}




/**
 * @brief  澶勭悊鏀跺埌鐨勫崟涓瓧鑺? * @param  rx_data: 涓插彛涓柇閲屾敹鍒扮殑 1 涓瓧鑺傛暟鎹? */
void RS485_Receive_Byte(uint8_t rx_data)
{
//    uint8_t calc_sum = 0;
//    static uint8_t rx_len = 0;
//    static uint8_t rx_buf[16];
//    static uint8_t rx_buf_idx = 0;

//    switch (rx_state)
//    {
//        case S_WAIT_HEAD:
//            if (rx_data == 0xAA)
//            {
//                rx_buf_idx = 0;
//                rx_buf[rx_buf_idx++] = rx_data;
//                rx_state = S_WAIT_LEN;
//            }
//            break;

//        case S_WAIT_LEN:
//            if (rx_data >= 5 && rx_data <= 16)
//            {
//                rx_len = rx_data;
//                rx_buf[rx_buf_idx++] = rx_data;
//                rx_state = S_WAIT_ADDR;
//            }
//            else
//            {
//                rx_state = S_WAIT_HEAD;
//            }
//            break;

//        case S_WAIT_ADDR:
//            if (rx_data == Local_Addr)
//            {
//                rx_buf[rx_buf_idx++] = rx_data;
//                rx_state = S_WAIT_CMD;
//            }
//            else
//            {
//                rx_state = S_WAIT_HEAD;
//            }
//            break;

//        case S_WAIT_CMD:
//            rx_cmd = rx_data;
//            rx_buf[rx_buf_idx++] = rx_data;
//            if (rx_buf_idx >= rx_len - 1)
//                rx_state = S_WAIT_SUM;
//            else
//                rx_state = S_WAIT_DATA;
//            break;

//        case S_WAIT_DATA:
//            rx_buf[rx_buf_idx++] = rx_data;
//            if (rx_buf_idx >= rx_len - 1)
//                rx_state = S_WAIT_SUM;
//            break;

//        case S_WAIT_SUM:
//        {
//            for (int i = 0; i < rx_len - 1; i++)
//                calc_sum += rx_buf[i];

//            if (calc_sum == rx_data)
//            {
//                if (rx_cmd == 0x01)
//                    Flag_Read_Temp_CMD = 1;
//                else if (rx_cmd == 0x02)
//                    Flag_Read_Temp_CMD = 2;
//                else if (rx_cmd == 0x03)
//                    Flag_Read_Temp_CMD = 3;
//                else if (rx_cmd == 0x04)
//                    Flag_Read_Temp_CMD = 4;
//                else if (rx_cmd == 0x05)
//                {
//                    uint8_t  ch     = rx_buf[4];
//                    uint16_t target = rx_buf[5] | (rx_buf[6] << 8);
//                    if (ch < 8 && Temp_Array[ch] > 0)
//                        CalibOffset[ch] = (int16_t)target - (int16_t)Temp_Array[ch] + CalibOffset[ch];
//                    // No Flash write here, saved by 0x08 batch
//                }
//                else if (rx_cmd == 0x06)
//                    Flag_Read_Temp_CMD = 6;
//                else if (rx_cmd == 0x07)
//                {
//                    for (int i = 0; i < 8; i++) CalibOffset[i] = 0;
//                }
//                else if (rx_cmd == 0x08)
//                {
//                    EEPROM_Save_Calib();
//                    Send_All_Calib_HEX(CalibOffset);
//                }
//            }
//            rx_state = S_WAIT_HEAD;
//            break;
//        }

//        default:
//            rx_state = S_WAIT_HEAD;
//            break;
//		}
}


float temperature;	
void Application()
{
//	PT100_Select_Channel(0);
//	temperature = MAX31865_ReadTemp();
//	HAL_Delay(1000);
	
	// 涓绘澘鍙?0x01 鎸囦护锛岀储瑕佹暟鎹?
//    if (Flag_Read_Temp_CMD == 1)
//    {
//        Flag_Read_Temp_CMD = 0; 
//        
//        // Temp_Array 鏄噰闆嗙殑娴嬫俯鐗堟暟鎹?//        Send_All_Temp_Array_HEX(Temp_Array);
//    }
//		
//		//娴嬭瘯鍛戒护锛氳疆璇㈡墍鏈夊脊澶存俯搴?//		if (Flag_Read_Temp_CMD == 2)
//    {
//				Enable_Scan_Array = 0; 
//        Flag_Read_Temp_CMD = 0;
//			
//				Channel_x_To_Read = 0;
//			  scan_state = 0; 
//			
//        Enable_Scan_Array = 1; 
//    }
//		//娴嬭瘯鍛戒护锛氬仠姝㈣疆璇?//		if (Flag_Read_Temp_CMD == 3)
//    {
//					Flag_Read_Temp_CMD = 0;
//			
//			    Enable_Scan_Array=0;
//					Channel_x_To_Read = 0;
//			    scan_state = 0; 
//    }

//		//璇诲崟寮瑰ご娓╁害
//		if (Flag_Read_Temp_CMD == 4)
//    {
//					Flag_Read_Temp_CMD = 0; 
//			
//					Enable_Scan_Array = 0;
//					Channel_x_To_Read = 0;
//			    scan_state = 0; 
//			
//					uint8_t ch_dan =0;
//					PT100_Select_Channel(ch_dan);
//					HAL_Delay(5); 
//					RTD_Driver_WriteReg(0x00, 0xB1); 
//					HAL_Delay(65); 

//					uint16_t Actual_Temp = RTD_Driver_Read_Temp();
//					Send_Temp_String(ch_dan, Actual_Temp);
//    }
//		
//		// 鏌ヨ鍏ㄩ儴鏍″噯鍋忕Щ
//		if (Flag_Read_Temp_CMD == 6)
//		{
//			Flag_Read_Temp_CMD = 0;
//			Send_All_Calib_HEX(CalibOffset);
//		}
//    if (Enable_Scan_Array == 1)
//    {
        Get_All_Temp_To_Array(); 
//    }	
		
}



//杞璇诲彇姣忎釜閫氶亾鐨勬俯搴︿繚瀛樺埌鏁扮粍锛歍emp_Array
//淇濆瓨鏃朵細鍔犱笂鏍″噯鏁版嵁CalibOffset鏁扮粍

void Get_All_Temp_To_Array(void)
{
    static uint32_t timer_tick = 0;     
    
    switch(scan_state)
    {
        case 0:  // 鍒囨崲閫氶亾
            PT100_Select_Channel(Channel_x_To_Read);
            timer_tick = uwTick;         
            scan_state = 1;                 
            break;
            
        case 1: // 寮€濮嬭浆鎹?            if((uwTick - timer_tick) >= 5) 
            {
                RTD_Driver_WriteReg(0x80, 0xB1); // 鍚姩杞崲
                timer_tick = uwTick;             
                scan_state = 2;                  
            }
            break;
            
        case 2: // 璇诲彇鏁版嵁
            if((uwTick - timer_tick) >= 150)
            {
                // 璇诲彇鍘熷娓╁害
                uint16_t raw = RTD_Driver_Read_Temp();
                int32_t cal = raw;
                if (raw > 0) cal += CalibOffset[Channel_x_To_Read]; //鍔犳牎鍑嗘暟缁?                if (cal < 0) cal = 0; //濡傛灉璐熸俯搴︾疆闆?                if (cal > 65535) cal = 65535; 
                Temp_Array[Channel_x_To_Read] = (uint16_t)cal;                
								Fault_Status[0] = RTD_Driver_ReadReg(0x00);
								Fault_Status[1] = RTD_Driver_ReadReg(0x01);
								Fault_Status[2] = RTD_Driver_ReadReg(0x02);
								Fault_Status[3] = RTD_Driver_ReadReg(0x03);
								Fault_Status[4] = RTD_Driver_ReadReg(0x04);
								Fault_Status[5] = RTD_Driver_ReadReg(0x05);
								Fault_Status[6] = RTD_Driver_ReadReg(0x06);
								Fault_Status[7] = RTD_Driver_ReadReg(0x07);

                Channel_x_To_Read++;
                if(Channel_x_To_Read >= 8) 
                {
										Channel_x_To_Read = 0; 
                }
								
                scan_state = 0; 
            }
            break;
    }
}

/** * @brief  灏?8 涓€氶亾鐨勬俯搴︽暟缁勬墦鍖呮垚绾?HEX 浜岃繘鍒跺抚涓€娆℃€у彂閫?
* @param  temp_array: 鎸囧悜娓╁害鏁扮粍鐨勬寚閽?
*/

void Send_All_Temp_Array_HEX(uint16_t *temp_array)
{
    uint8_t tx_buf[50]; // 鎬婚暱: 澶?1) + 鍧€(1) + 闀?1) + 鏁版嵁(16) + 鏍￠獙(1) = 20
    uint8_t sum = 0;
    
    // 鍗忚澶?(閫傞厤涓绘澘 System_UART_Receiver)
    tx_buf[0] = 0xAB;                 // 甯уご
    tx_buf[1] = 21;                   // 甯ч暱搴?    tx_buf[2] = Local_Addr;           // 鍦板潃 (瀵瑰簲 SYS_RX_Data[2])
    tx_buf[3] = 0x30;                 // 鎸囦护鐮?(瀵瑰簲 System_Command 閲岀殑 cmd = SYS_RX_Data[3]锛岃繖閲屽亣璁?x30鏄笂浼犳俯搴︽寚浠?
    
    // 8 涓€氶亾鐨勬俯搴︽暟鎹?(鎷嗗垎楂樹綆 8 浣?
    for(int i = 0; i < 8; i++)
    {
        tx_buf[4 + (i * 2)]     = (uint8_t)(temp_array[i] >> 8);   // 楂?8 浣?        tx_buf[4 + (i * 2) + 1] = (uint8_t)(temp_array[i] & 0xFF); // 浣?8 浣?    }
    
    // 璁＄畻鏍￠獙鍜? 
    for(int i = 0; i < 20; i++)
    {
        sum += tx_buf[i];
    }
    tx_buf[20] = sum; 
    
    RS485_TX_ENABLE(); 
		
    HAL_UART_Transmit(&huart2, tx_buf, 21, 100); 
    
    HAL_Delay(2); 
    
    RS485_RX_ENABLE(); 
}



void Send_All_Calib_HEX(int16_t *offset_array)
{
    uint8_t tx_buf[30];
    uint8_t sum = 0;
    tx_buf[0] = 0xAB;
    tx_buf[1] = 22;
	tx_buf[2] = 0x11;
    tx_buf[3] = Local_Addr;
    tx_buf[4] = 0x31;
    for (int i = 0; i < 8; i++)
    {
        tx_buf[5 + i*2]     = (uint8_t)(offset_array[i] & 0xFF);
        tx_buf[5 + i*2 + 1] = (uint8_t)((offset_array[i] >> 8) & 0xFF);
    }
    for (int i = 0; i < 21; i++) sum += tx_buf[i];
    tx_buf[21] = sum;
    RS485_TX_ENABLE();
    HAL_UART_Transmit(&huart2, tx_buf, 22, 100);
    while(__HAL_UART_GET_FLAG(&huart2, UART_FLAG_TC) == RESET);
    RS485_RX_ENABLE();
}

/***********************************************************************************************
 * 鍚?   绉? System_UART_Receiver()
 * 鍔?   鑳? 绯荤粺涓插彛鎺ユ敹,娉㈢壒鐜?15200 
 * 鍏ュ彛鍙傛暟: 鏃?
 * 鍑哄彛鍙傛暟: 鏃?***********************************************************************************************/
void System_UART_Receiver(uint8_t rx_data)
{ 
	static uint8_t UART_RxIndx = 0,SysRecState = HEADER;
	uint8_t Data,i,CheckSum = 0;
	Data = rx_data;
	if(RX_Receive_State == 1)
	{
		UART_RxIndx = 0;
		SysRecState = HEADER;
		return;
	}
	
	switch(SysRecState)
	{
		case HEADER:
			if(Data == 0xAA)
			{
				UART_RxIndx = 0;
				CheckSum = 0;						
				SYS_UART_TimeOut = 5;
				SYS_RX_Data[UART_RxIndx++] = Data;
				SysRecState = PACKAGELENGTH;
				HAL_GPIO_TogglePin(C_P_OUT4_GPIO_Port,C_P_OUT4_Pin);
			}
			else SysRecState = HEADER;
			break;
		case PACKAGELENGTH:
			if(Data>3)
			{
				SYS_UART_TimeOut = 5;
				SYS_RX_Data[UART_RxIndx++] = Data;
				SysRecState = COMMANDDATD;
			}
			else SysRecState = HEADER;
			break;
		case COMMANDDATD:
			if(UART_RxIndx<SYS_RX_Data[1]-1)
			{
				SYS_UART_TimeOut = 5;
				SYS_RX_Data[UART_RxIndx++] = Data;
			}
			else
			{
				SYS_RX_Data[UART_RxIndx++] = Data;
				CheckSum = 0;
				for(i = 0;i<UART_RxIndx-1;i++)
				{
					CheckSum += SYS_RX_Data[i];
				}
				if(CheckSum == SYS_RX_Data[UART_RxIndx-1])		//鏍￠獙鍜?   鍜屽湴鍧€鏍￠獙    &&((SYS_RX_Data[2]&0x0F) == Local_Addr))
				{
					RX_Receive_State = 1; 
					UART_RxIndx = 0;
				}
				SysRecState = HEADER;
				
			}
			break;
	}	
	
}
//void System_UART_Receiver(void)
//{ 
//	static uint8_t UART_RxIndx = 0,SysRecState = HEADER;
//	uint8_t Data,i,CheckSum = 0;
//	if(__HAL_UART_GET_FLAG(&huart2,UART_FLAG_RXNE))
//	{
//		__HAL_UART_CLEAR_FLAG(&huart2,UART_FLAG_RXNE);
//		Data = (uint8_t)huart2.Instance->RDR;
//		if(SYS_UART_TimeOut == 0)
//		{
//			UART_RxIndx = 0;
//			SysRecState = HEADER;
//		}
//		if(RX_Receive_State == 1)		//濡傛湁寰呭鐞嗘暟鎹紝鍒欎笉缁х画
//		{
//			UART_RxIndx = 0;
//			SysRecState = HEADER;	
//		}
//		else
//		{
//			switch(SysRecState)
//			{
//				case HEADER:
//					if(Data == 0xAA)
//					{
//						UART_RxIndx = 0;
//						CheckSum = 0;						
//						SYS_UART_TimeOut = 5;
//						SYS_RX_Data[UART_RxIndx++] = Data;
//						SysRecState = PACKAGELENGTH;
//						HAL_GPIO_TogglePin(C_P_OUT4_GPIO_Port,C_P_OUT4_Pin);
//					}
//					else SysRecState = HEADER;
//					break;
//				case PACKAGELENGTH:
//					if(Data>3)
//					{
//						SYS_UART_TimeOut = 5;
//						SYS_RX_Data[UART_RxIndx++] = Data;
//						SysRecState = COMMANDDATD;
//					}
//					else SysRecState = HEADER;
//					break;
//				case COMMANDDATD:
//					if(UART_RxIndx<SYS_RX_Data[1]-1)
//					{
//						SYS_UART_TimeOut = 5;
//						SYS_RX_Data[UART_RxIndx++] = Data;
//					}
//					else
//					{
//						SYS_RX_Data[UART_RxIndx++] = Data;
//						CheckSum = 0;
//						for(i = 0;i<UART_RxIndx-1;i++)
//						{
//							CheckSum += SYS_RX_Data[i];
//						}
//						if(CheckSum == SYS_RX_Data[UART_RxIndx-1])		//鏍￠獙鍜?   鍜屽湴鍧€鏍￠獙    &&((SYS_RX_Data[2]&0x0F) == Local_Addr))
//						{
//							RX_Receive_State = 1; 
//							UART_RxIndx = 0;
//						}
//						SysRecState = HEADER;
//						
//					}
//					break;
//			}
//		}
//	}	
//}

