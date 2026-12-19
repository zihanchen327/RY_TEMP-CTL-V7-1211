#include "PT100_Switch.h"


// 初始化通道
void PT100_Channel_Init()
{
	PT100_Select_Channel(0);
	HAL_Delay(5);	
}

	
/**
 * @brief 选通指定的 PT100 通道 (0-7)
 * @param channel 0~7
 */
void PT100_Select_Channel(uint8_t channel)
{
    if (channel > 7) return;
		DIS_MUX1();
		DIS_MUX2();

  	// channel低位 (S0)
    if (channel & 0x01) {  
        SET_S0();
    } else {
        RESET_S0();
    }

    // channel高位 (S1)
    if (channel & 0x02) {  
        SET_S1();
    } else {
        RESET_S1();
    }

    // 0-3切换芯片1.4-7通道切换芯片2 
    if (channel < 4) 
    {
        EN_MUX1();
    } 
    else 
    {
        EN_MUX2();
    }
}



