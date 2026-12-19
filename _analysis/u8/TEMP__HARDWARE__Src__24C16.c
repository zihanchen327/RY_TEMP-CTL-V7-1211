#include "24C16.h"

int16_t CalibOffset[8] = {-70, -17, 62, 155, -90, -30, 35, 115};

// 24C16璁惧鍦板潃: 楂?浣嶅湴鍧€宓屽叆
static uint8_t EEPROM_DevAddr(uint16_t addr)
{
    return (uint8_t)((EEPROM_24C16_ADDR | ((addr >> 8) & 0x07)) << 1);
}

// EEPROM 椤靛啓鍏?(澶勭悊椤佃竟鐣? 24C16姣忛〉16瀛楄妭)
static HAL_StatusTypeDef EEPROM_Write(uint16_t addr, uint8_t *data, uint16_t len)
{
    HAL_StatusTypeDef ret = HAL_OK;
    uint16_t pos = 0;

    while (pos < len)
    {
        uint8_t dev_addr = EEPROM_DevAddr(addr + pos);
        uint8_t page_remain = 16 - ((addr + pos) & 0x0F);
        uint8_t chunk = (len - pos) > page_remain ? page_remain : (len - pos);

        ret = HAL_I2C_Mem_Write(&hi2c1, dev_addr, (addr + pos) & 0xFF,
                                I2C_MEMADD_SIZE_8BIT, data + pos, chunk, 10);
        if (ret != HAL_OK) return ret;

        pos += chunk;
        HAL_Delay(6);  // 绛夊緟EEPROM鍐呴儴鍐欏懆鏈?5ms max)
    }
    return ret;
}

// EEPROM 璇诲彇
static HAL_StatusTypeDef EEPROM_Read(uint16_t addr, uint8_t *data, uint16_t len)
{
    uint8_t dev_addr = EEPROM_DevAddr(addr);
    return HAL_I2C_Mem_Read(&hi2c1, dev_addr, addr & 0xFF,
                            I2C_MEMADD_SIZE_8BIT, data, len, 10);
}

// 浠嶦EPROM鍔犺浇鏍″噯鏁版嵁
void EEPROM_Load_Calib(void)
{
    uint8_t buf[18];
    if (EEPROM_Read(EEPROM_CALIB_OFFSET, buf, 18) != HAL_OK)
        return;

    if (buf[0] != 0xA5 || buf[1] != 0xA5)  // Magic鏍￠獙
        return;

    for (int i = 0; i < 8; i++)
        CalibOffset[i] = (int16_t)(buf[2 + i * 2] | (buf[3 + i * 2] << 8));
}

// 淇濆瓨鏍″噯鏁版嵁鍒癊EPROM
void EEPROM_Save_Calib(void)
{
    uint8_t buf[18];
    buf[0] = 0xA5;  // Magic
    buf[1] = 0xA5;

    for (int i = 0; i < 8; i++)
    {
        buf[2 + i * 2]     = (uint8_t)(CalibOffset[i] & 0xFF);
        buf[3 + i * 2]     = (uint8_t)((CalibOffset[i] >> 8) & 0xFF);
    }

    EEPROM_Write(EEPROM_CALIB_OFFSET, buf, 18);
}
