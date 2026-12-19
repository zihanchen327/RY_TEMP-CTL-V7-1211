#include "PinIO.h"

// 鎺у埗鍗曡矾 LED (index: 1-4, state: 1=浜?0=鐏?
void SetLed(uint8_t index, uint8_t state)
{
    switch(index)
    {
        case 1:
            if(state) Set_P_OUT1;
            else      Reset_P_OUT1;
            break;
        case 2:
            if(state) Set_P_OUT2;
            else      Reset_P_OUT2;
            break;
        case 3:
            if(state) Set_P_OUT3;
            else      Reset_P_OUT3;
            break;
        case 4:
            if(state) Set_P_OUT4;
            else      Reset_P_OUT4;
            break;
        default:
            break;
    }
}

// 涓€娆℃€ц缃?璺?LED (mask: bit0-bit3 瀵瑰簲 LED1-LED4)
void SetAllLed(uint8_t mask)
{
    for(int i=0; i<4; i++)
    {
        SetLed(i+1, (mask >> i) & 0x01);
    }
}

// 璇诲彇 4 浣嶆嫧鐮佸紑鍏崇‘瀹氳澶囧湴鍧€ (0-15)
uint8_t GetBoardAddress(void)
{
    uint8_t addr = 0x00;
    if(Get_ADD1 == GPIO_PIN_RESET) addr |= 0x01;
    if(Get_ADD2 == GPIO_PIN_RESET) addr |= 0x02;
    if(Get_ADD3 == GPIO_PIN_RESET) addr |= 0x04;
    if(Get_ADD4 == GPIO_PIN_RESET) addr |= 0x08;
    return addr;
}
