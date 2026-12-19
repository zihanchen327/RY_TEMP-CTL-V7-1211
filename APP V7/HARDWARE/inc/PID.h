#ifndef __PID_H_
#define __PID_H_

/* 本文件中标注“新增逻辑”的段落，是“掌锐离线老化柜上3层”改造新增/改写的逻辑 */

#include "main.h"
#include "stdio.h"
#include "math.h"

#define PID_Debug 0
#define PID_ERROR_LOWER_LIMIT -5.0f  // 替换硬编码的-5，宏定义便于维护
#define PID_MIN_OUTPUT     0       // 输出下限（加热场景无负输出，若支持制冷可设为-90）
#ifndef MAX_PID_CHANNEL
#define MAX_PID_CHANNEL 1         // 睿音老化柜 V7.0：单温区（1路PID同步驱动加温1/加温2）
#endif

// PID结构体（每个通道独立实例）
typedef struct 
{
    float 	Proportion;         // 比例增益
    float 	Integral;           // 积分增益
    float 	Max_Integral;		// 最大积分点
    float 	Derivative;         // 微分增益
    float 	NowError;			// 当前误差
    float 	LastError;          // 前一个误差
    float 	PrevError;          // 前前一个误差
    float 	SumError;           // 误差累加
    float 	MaxError;			// 最大误差
    float 	MinError;			// 最小误差
    float 	dError;				// 微分误差
    uint8_t PT100_Chan;			// 该PID对应的PT100采集通道
} PID_HandleTypeDef;

// 四通道独立PID实例（替换原全局单例）
extern PID_HandleTypeDef PidCh[MAX_PID_CHANNEL];
extern float SetPoint[MAX_PID_CHANNEL];  // 每个通道独立的目标温度

extern uint8_t PID_MAX;

int8_t pid_pro(PID_HandleTypeDef* Pid, float NowPoint); // pid 控制输出

#endif
