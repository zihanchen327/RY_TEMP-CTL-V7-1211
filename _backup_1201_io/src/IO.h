#ifndef __IO_H_
#define __IO_H_

/* 本文件中标注“新增逻辑”的段落，是“掌锐离线老化柜上3层”改造新增/改写的逻辑 */

#include "main.h"
#include "APP.h"


void Set_One_IO_OUT(uint8_t Chanle,uint8_t EN);
void Set_All_IO_OUT(uint8_t* EN);
void Get_Out_IO(uint8_t* Data);
void Get_In_IO(uint8_t* Data);
extern bool Heat_Stop[MAX_PID_CHANNEL];
extern bool Power_Fault_Stop[MAX_PID_CHANNEL]; // 新增逻辑：运行中掉电/烟感故障锁存（全关+解门锁，重开PID清零）
bool Cool_Done(uint8_t ch);       // 该层是否已降到"降温目标温度"（允许开门）
bool Layer_Powered(uint8_t ch);   // 新增逻辑：该层是否已上电（0=急停断电，必须允许开门）

void Signal_Dispose(void);
void Radiating(void);

// -------------------------- 函数声明 --------------------------
void Area_Button_Process(void);  // 区域按钮处理

// 声明手动锁操作函数（对外接口）
void Clear_Manual_Op_Lock(uint8_t ch);
void Set_Manual_Op_Lock(uint8_t ch);
bool Get_Manual_Op_Lock(uint8_t ch);
#endif
