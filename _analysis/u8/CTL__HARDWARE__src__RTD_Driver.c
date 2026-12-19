#include "RTD_Driver.h"


//RTD_Driver(RTD温度采集芯片驱动)的功能是完成MX31865芯片的温度读写操作

extern SPI_HandleTypeDef hspi1;

#define RTD_Driver_CS_LOW()   HAL_GPIO_WritePin(SPI_NSS_GPIO_Port, SPI_NSS_Pin, GPIO_PIN_RESET)
#define RTD_Driver_CS_HIGH()  HAL_GPIO_WritePin(SPI_NSS_GPIO_Port, SPI_NSS_Pin, GPIO_PIN_SET)

/* * 向 MAX31865 写入一个字节
 * reg: 寄存器地址 (例如 0x00)
 * data: 要写入的数据
 */
void RTD_Driver_WriteReg(uint8_t reg, uint8_t data) 
{
    uint8_t tx_data[2];
    // 数据手册写操作：地址最高位置 1 (即 Address | 0x80)
    tx_data[0] = reg | 0x80; 
    tx_data[1] = data;
    
    RTD_Driver_CS_LOW();
    HAL_SPI_Transmit(&hspi1, tx_data, 2, 100);
    RTD_Driver_CS_HIGH();
}

/* * 从 MAX31865 读取一个字节
 * reg: 寄存器地址
 */
uint8_t RTD_Driver_ReadReg(uint8_t reg) 
{
    uint8_t tx_data[2];
    uint8_t rx_data[2];
    
    // 读操作：地址最高位置 0 (即 Address & 0x7F)
    tx_data[0] = reg & 0x7F; 
    tx_data[1] = 0xFF; // 发送 0xFF 产生时钟信号以接收数据
    
    RTD_Driver_CS_LOW();
    HAL_SPI_TransmitReceive(&hspi1, tx_data, rx_data, 2, 100);
    RTD_Driver_CS_HIGH();
    
    return rx_data[1]; // 返回接收到的第二个字节数据
}

/* MAX31865 初始化 */
void RTD_Driver_Init(void) 
{
    // 配置寄存器地址为 0x00
    // 配置参数示例: 0xC2 (二进制: 1100 0010)
    // Bit 7: VBIAS = 1 (ON)
    // Bit 6: 转换模式 = 1 (自动连续转换)
    // Bit 5: 1-shot = 0
    // Bit 4: 3线制 = 0 (如果是3线制设为1，2/4线制设为0)
    // Bit 3-2: 故障检测 = 00
    // Bit 1: 故障状态清除 = 1 (清除已有故障)
    // Bit 0: 50/60Hz 滤波 = 0 (60Hz)
    
    RTD_Driver_WriteReg(0x00, 0x10); 
    
    // 初始化后延时
    HAL_Delay(100);
}


// 硬件配置常量
#define R_REF      400.0f  // 板子上的参考电阻 (400欧)
#define R_ZERO     100.0f  // PT100 在 0℃ 时的电阻 (100欧)

/**
 * @brief  读取 MAX31865 的原始 ADC 数据转换为温度，模拟开关有导通电阻，需要加上否则外部电阻不准确会导致数据偏差
 * @param  adc_data: 包含 Fault 位的 16 位原始寄存器数据，需剔除一位
 * @retval 放大 100 倍的温度值 (如 2530 代表 25.30℃)
 */
uint16_t RTD_Driver_Read_Temp()
{
    uint16_t adc_data = 0;
    uint8_t msb = 0, lsb = 0;
		float temp_C = 0;
	
		if(RTD_Driver_ReadReg(0x07) == 0)
		{
			msb = RTD_Driver_ReadReg(0x01);
			lsb = RTD_Driver_ReadReg(0x02);
			adc_data = (msb << 8) | lsb;
			adc_data >>= 1;
			if (adc_data > 32700) return 0;

			float R_rtd = ((float)adc_data * 400.0f) / 32768.0f;
			R_rtd += 4.5f;
			temp_C = (R_rtd - 100.0f) / 0.385f;
	//		float temp_C = R_rtd;
		}
		else
		{
			temp_C = 0;
		}
    return (uint16_t)(temp_C * 100.0f);
}


