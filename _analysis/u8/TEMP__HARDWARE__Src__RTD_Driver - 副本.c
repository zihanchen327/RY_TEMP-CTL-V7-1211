//#include "max31865.h"
#include "RTD_Driver.h"

extern SPI_HandleTypeDef hspi1; // 引用SPI1句柄

// SPI 单字节读写
uint8_t MAX31865_ReadWriteByte(uint8_t txdata)
{
    uint8_t rxdata;
    HAL_SPI_TransmitReceive(&hspi1, &txdata, &rxdata, 1, 100);
    return rxdata;
}

// 初始化MAX31865
// type: 0=2/4线PT100; 1=3线PT100
void MAX31865_Init(uint8_t type)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // 初始化CS引脚 PA4
    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_InitStruct.Pin = MAX31865_CS_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(MAX31865_CS_GPIO_PORT, &GPIO_InitStruct);

    MAX31865_CS_HIGH();
    HAL_Delay(100);

    if(type == 1)
    {
        // 3线制配置
        MAX31865_WriteReg(MAX31865_WRITE_CONF,
            MAX31865_AUTO_MODE | MAX31865_3WIRE | MAX31865_FAULT_CLEAR | MAX31865_FILT_50HZ);
    }
    else
    {
        // 2/4线制配置
        MAX31865_WriteReg(MAX31865_WRITE_CONF,
            MAX31865_AUTO_MODE | MAX31865_2WIRE_4WIRE | MAX31865_FAULT_CLEAR | MAX31865_FILT_50HZ);
    }
}

// 读寄存器
uint8_t MAX31865_ReadReg(uint8_t reg)
{
    uint8_t val;
    MAX31865_CS_LOW();
    MAX31865_ReadWriteByte(reg);
    val = MAX31865_ReadWriteByte(0xFF);
    MAX31865_CS_HIGH();
    return val;
}

// 写寄存器
void MAX31865_WriteReg(uint8_t reg, uint8_t data)
{
    MAX31865_CS_LOW();
    MAX31865_ReadWriteByte(reg);
    MAX31865_ReadWriteByte(data);
    MAX31865_CS_HIGH();
}

// 读取原始RTD值
uint16_t MAX31865_ReadRTD(void)
{
    uint16_t rtd;
    uint8_t msb, lsb;

    msb = MAX31865_ReadReg(MAX31865_READ_RTD_MSB);
    lsb = MAX31865_ReadReg(MAX31865_READ_RTD_LSB);

    rtd = (msb << 8) | lsb;
    rtd >>= 1;
    return rtd;
}

// 读取温度（℃）
float MAX31865_ReadTemp(void)
{
    uint16_t rtd = MAX31865_ReadRTD();
    float temp;
    temp = (float)rtd * 0.00390625f;
    return temp;
}

