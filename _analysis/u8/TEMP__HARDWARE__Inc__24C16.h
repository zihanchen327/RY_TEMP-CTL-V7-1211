#ifndef __24C16_H__
#define __24C16_H__

#include "main.h"
#include "i2c.h"

#define EEPROM_24C16_ADDR     0x50       // 7-bit I2C base address (A2=A1=A0=GND)
#define EEPROM_CALIB_OFFSET   0x0000     // Calibration data base offset in EEPROM

extern int16_t CalibOffset[8];

void EEPROM_Load_Calib(void);
void EEPROM_Save_Calib(void);

#endif /* __24C16_H__ */
