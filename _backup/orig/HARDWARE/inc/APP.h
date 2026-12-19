#ifndef __APP_H_
#define __APP_H_

#include "main.h"
#include "usart.h"
#include "tim.h"
#include "math.h"
#include "string.h"
#include "stdio.h"
#include "PID.h" 
#include "IIC.h"
#include "IO.h"
#include "IOExp.h"
#include "stdbool.h"
#define STM32_FLASH_SIZE 256 	 		//所选STM32的FLASH容量大小(单位为K)
#if STM32_FLASH_SIZE < 256
#define STM_SECTOR_SIZE 1024 //字节
#else
#define STM_SECTOR_SIZE 2048
#endif

#define STM32_FLASH_BASE    0x08000000   	//STM32 FLASH的起始地址
#define FLASH_APP1_ADDR			0x08009000  	//应用程序起始地址(存放在FLASH)
#define FLASH_APP1_Status		0x08008800  	//状态存放地址

// 核心PWM/TIM配置（按你的要求设置）
#define Time_Cnt 500                  // TIM8的ARR值（周期总计数值）
#define PWM_MAX_SCALE_DEFAULT 100     // PWM默认最大比例（100%）
#define PWM_MAX_SCALE_HARD_LIMIT 100  // PWM硬件最大比例（100%，允许100%占空比）
#define BOARD_COUNT_EEPROM_ADDR 0x200   // 鏉挎暟淇濆瓨鍦板潃

/*****************************宏定义*******************************************************/
#define HEADER								0
#define PACKAGELENGTH					1
#define COMMANDDATD						2
// -------------------------- 传感器/控制参数 --------------------------
#define PT100_MAX_CHANNEL       128      // PT100最大采集通道数
#define NTC_B_VALUE             3435    // NTC传感器B值（可校准）
#define NTC_RP_VALUE            10000   // NTC常温电阻（10K）
#define NTC_T2_VALUE            298.15f // 25℃对应绝对温度（273.15+25） 
#define PID_LOW_TEMP_LIMIT      10.0f   // PID低温保护阈值（℃）
// -------------------------- 串口指令码 --------------------------
#define Info_Query						0xFF		//读版本
#define Set_All_Out_Y    			0x01		//设置全部输出Y
#define Set_One_Out_Y    			0x02		//设置单个输出Y
#define Get_Out_Y    					0x03		//读取输出Y
#define Get_In_X    					0x04		//读取输入X
#define Set_NTC_PID_Chanle  	0x05		//设置PID采集通道
#define Get_All_Temp          0x06		//获取所有弹头温度值
#define Set_Temp     					0x07		//设置温度
#define Set_PID_EN     				0x08		//PID工作使能(控制指定区域)
#define Get_PID_Temp					0x09		//获取PID通道温度
#define Get_PID_Data					0x0A		//获取PID参数设置
#define Set_PID_Data					0x0B		//写入PID参数设置
#define Get_PID_Chanle_4CH		0x0C		//获取4通道PID采集通道
#define Get_Set_Temp          0x0D    // 读取四个区域设置的温度
#define Get_PID_EN_4CH        0x0E    // 新增：获取4通道PID使能状态
// 新增串口指令：读取区域状态数组
#define Get_Area_State      	0x0F    // 读取4区域状态（指令码0x0F）
#define Set_PWM_Max_Scale   	0x10  // 设置PWM最大量程指令码
#define Get_PWM_Max_Scale   	0x11  // 读取PWM最大量程指令码（可选，建议配套实现）
#define Get_ERR_FLAG    			0x20		//读取错误状态
#define Get_Single_Temp       0x13    // 获取单个弹头温度
#define Get_MB_Temp       		0x14    // 获取主板温度
#define SetPF_Temp       			0x15    // 设置排风温度

#define IAP_Reset							0xFA		//清除IAP标志位，并复位
#define Cmd_Forwarding				0xEE		//转发指令

// 新增串口指令：设置测温板个数
#define Set_BOARD_NUMB        0x12		//设置测温板个数
//校准指令:
//#define Set_Calib_Offset      0x15    //	校准单通道
#define Get_TempBoard_Calib   0x16  	//	查单板偏移
#define Get_All_Calib         0x18  	//查全部偏移
#define Calib_All_Channels    0x19 		//校准全部温度
#define Clear_All_Calib       0x1A    //清除全部偏移

// -------------------------- 测温板指令码 --------------------------
#define CMD_RECV_TEMP_BOARD  	0x30  //  0x30 是测温板发数据过来的指令
#define CMD_RECV_CALIB_BOARD  0x31

#define EN_EAB()  		HAL_GPIO_WritePin(EAB_GPIO_Port,EAB_Pin,GPIO_PIN_RESET)
#define DIS_EAB()  	HAL_GPIO_WritePin(EAB_GPIO_Port,EAB_Pin,GPIO_PIN_SET)

#define SET_S0()  		HAL_GPIO_WritePin(S0_GPIO_Port,S0_Pin,GPIO_PIN_SET)
#define RESET_S0()  	HAL_GPIO_WritePin(S0_GPIO_Port,S0_Pin,GPIO_PIN_RESET)
#define SET_S1()  		HAL_GPIO_WritePin(S1_GPIO_Port,S1_Pin,GPIO_PIN_SET)
#define RESET_S1()  	HAL_GPIO_WritePin(S1_GPIO_Port,S1_Pin,GPIO_PIN_RESET)



// -------------------------- 系统错误码 --------------------------
typedef enum
{
	SYS_OK							=	0x00,			//系统正常
	SYS_FAN1_ERR					=	0x01,			//1风机过载错误
	SYS_FAN2_ERR				  =	0x02,			//2风机过载错误
	SYS_FAN3_ERR			    =	0x03,			//3风机过载错误	
	SYS_FAN4_ERR		      =	0x04,			//4风机过载错误
	SYS_PACK_ERR				=	0x05,			//心跳包异常	
	SYS_SMOKE1_ERR			= 0x06,			//烟感1异常
	SYS_SMOKE2_ERR			= 0x07,			//烟感2异常
	SYS_SMOKE3_ERR			= 0x08,			//烟感3异常
	SYS_SMOKE4_ERR			= 0x09,     //新增:烟感4异常
}TEMP_ERR;
// -------------------------- 串口响应码 --------------------------
typedef enum
{
	RESPONSE_Correct					=	0x01,			//命令正确
	RESPONSE_Error						=	0x02,   	//命令错误
	RESPONSE_VoidCom					=	0x03,    	//命令无效
	RESPONSE_Void							=	0x55, 		//空应答
	RESPONSE_VoidCommand			=	0xFF,			//无效命令
	RESPONSE_VerifyError			=	0xAA,			//校验出错
	RESPONSE_OperationSuccess =	0x11,			//操作成功
	RESPONSE_OperationFail		=	0x22,			//操作失败
	RESPONSE_Busy							=	0x33,			//应答忙
}Ack;

// ********** 1. 定义安全门引脚标识（常量，用于数组初始化）**********
typedef enum
{
    SAFE_OUT_Y01 = 0,  // 对应PEout(2)
    SAFE_OUT_Y03 = 1,  // 对应PEout(0)
    SAFE_OUT_Y05 = 2,  // 对应PBout(8)
    SAFE_OUT_Y35 = 3   // 对应PBout(14)
} SafeOut_ID_t;
// ************************ 2.定义通道配置结构体 ************************
typedef struct
{
    uint8_t PT100_Chan;    // 该通道对应的PT100采集通道
    SafeOut_ID_t SafeOut;  // 安全门引脚标识（替换原uint8_t，用枚举常量）
    uint32_t PWM_Channel;  // TIM8的PWM通道（CH1-CH4）
    bool FS_OFF;           // 该通道的安全门复位标记
    bool Superheat;        // 该通道的排风状态
} Channel_Config_t;


// -------------------------- 区域状态枚举（新增） --------------------------
typedef enum {
	  AREA_WAIT = 0,         // 空闲状态
	  AREA_RUN = 1,         // 运行状态
    AREA_STOP = 2,        // 停止状态
//    AREA_FORCE_UNLOCK = 3 // 强制解锁状态
} Area_State_E;

// -------------------------- 按键/指示灯/电磁门映射宏 --------------------------
//***************** （新增4通道）**********************//
// 按键引脚映射：端口 + 引脚  //（新增4通道） 
#define START_BTN_PORT(ch)    ((ch)==0?GPIOE:(ch)==1?GPIOC:(ch)==2?GPIOC:(ch)==3?GPIOB:GPIOA)   //X01-E5 X03-C13 X05-C15 X20-B1
#define START_BTN_PIN(ch)     ((ch)==0?GPIO_PIN_5:(ch)==1?GPIO_PIN_13:(ch)==2?GPIO_PIN_15:(ch)==3?GPIO_PIN_1:GPIO_PIN_0)
#define STOP_BTN_PORT(ch)     ((ch)==0?GPIOE:(ch)==1?GPIOC:(ch)==2?GPIOC:(ch)==3?GPIOE:GPIOA)   //X02-E6 X04-C14 X06-C0 X21-E7
#define STOP_BTN_PIN(ch)      ((ch)==0?GPIO_PIN_6:(ch)==1?GPIO_PIN_14:(ch)==2?GPIO_PIN_0:(ch)==3?GPIO_PIN_7:GPIO_PIN_0)
// 指示灯/电磁门引脚
#define START_LED_PIN(ch)    ((ch)==0?9:(ch)==1?10:(ch)==2?11:(ch)==3?28:0)   //Y11 Y12 Y13 Y34  启动灯
#define STOP_LED_PIN(ch)     ((ch)==0?16:(ch)==1?17:(ch)==2?18:(ch)==3?19:0)  //Y20 Y21 Y22 Y23  停止灯
#define LOCK_PIN(ch)         ((ch)==0?1:(ch)==1?3:(ch)==2?5:(ch)==3?29:0)     //Y01 Y03 Y05 Y35  门锁



// -------------------------- 按键参数宏（新增） --------------------------
#define LONG_PRESS_TIME 2000  // 长按2秒（ms）
#define KEY_DEBOUNCE_TIME 20  // 按键消抖时间（ms）


// -------------------------- 全局变量声明 --------------------------
extern uint8_t SYS_Status;// 系统状态
extern Channel_Config_t ChannelConfig[4];// 4通道配置
extern uint8_t RX_Receive_State;// 串口接收完成标记
extern uint8_t TEMP_Receive_State;// 串口接收完成标记

extern bool Run_Status;// 运行状态/PID全局使能
extern bool PID_EN[4];                   // 4个通道独立PID使能
extern uint16_t NTCValue[128];// NTC原始ADC值（12通道）
extern uint16_t TempValue[128];
extern uint16_t TempValue_Avg[128];// 转换后温度值（0.01℃单位）
extern int16_t TempBoard_Calib[16][8];

extern uint16_t Temp_Array[8];
extern uint8_t PF_Temp;
extern uint8_t PID_Early[4];

// -------------------------- 新增全局变量声明 --------------------------
extern Area_State_E Area_State_Array[4];    // 4区域运行/停止/解锁状态
extern bool Force_Unlock_State[4];          // 4区域强制解锁状态（true=解锁）
extern uint32_t Stop_Key_Press_Time[4];     // 停止按钮按下计时
extern bool Stop_Key_State[4];              // 停止按钮当前状态（消抖后）

extern void    FLASH_PageErase(uint32_t PageAddress);

void Set_SafeOut(SafeOut_ID_t safe_id, bool state);
void Update_Area_Led(uint8_t ch);
void LED_Run(void);
void Test_Init(void);
void System_Command(void);
void Temp_Command(void);
void CountALLTMP(void);
uint16_t ContTMP(uint16_t adc);
void System_UART_Receiver(void);
void Return_OperateState(UART_HandleTypeDef *huart,uint8_t RetComd);
void Return_DataFrame(UART_HandleTypeDef *huart,uint8_t* SourceBuffer,uint8_t DataLength);
void TIM2_Global_Interrupt(void);
void TIM8_UpDate_Interrupt(void);
uint8_t IAP_Write_Appbin(uint32_t WriteAddr,uint8_t *pBuffer,uint32_t NumToWrite);
void Update_Area_Led(uint8_t ch);  // 指示灯更新函数（新增声明）

//新增
void RS485_Send(uint8_t* Data,uint8_t Len);
void PC485_Send(uint8_t* Data,uint8_t Len);
void RS485_Send_Calib_Request(uint8_t target_addr, uint8_t ch, uint16_t target_temp);
void RS485_Send_Calib_Query(uint8_t target_addr);
void RS485_Send_Clear_Calib(uint8_t target_addr);
void RS485_Send_Save_Calib(uint8_t target_addr);
void Parse_TempBoard_Calib(uint8_t *rx_buf);
void Parse_Temp_Packet(uint8_t *rx_buf, uint8_t board_addr);
void Poll_Temp_Boards(void);
void TempBoard_UART_Receiver(void);
void RS485_Send_Read_Request(uint8_t target_addr);

void PT100_Channel_Init(void);
void PT100_Select_Channel(uint8_t channel);
void Get_All_Temp_To_Array(void);
#endif
