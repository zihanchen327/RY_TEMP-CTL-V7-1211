#ifndef __APP_H_
#define __APP_H_

/* 本文件中标注“新增逻辑”的段落，是“掌锐离线老化柜上3层”改造新增/改写的逻辑 */
/* IO 定义版本：老化柜温控板IO分配1201最新 */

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
#define Set_All_Out_Y    				0x01		//设置全部输出Y
#define Set_One_Out_Y    				0x02		//设置单个输出Y
#define Get_Out_Y    					0x03		//读取输出Y
#define Get_In_X    					0x04		//读取输入X
#define Set_NTC_PID_Chanle  			0x05		//设置PID采集通道
#define Get_All_Temp        			0x06		//获取所有弹头温度值
#define Set_Temp     					0x07		//设置老化温度和降温温度（第1个老化温度、第2个降温温度，单位0.1℃）
#define Set_PID_EN     					0x08		//PID工作使能(控制指定区域)
#define Get_PID_Temp					0x09		//获取PID通道温度
#define Get_PID_Data					0x0A		//获取PID参数设置
#define Set_PID_Data					0x0B		//写入PID参数设置
#define Get_PID_Chanle_4CH				0x0C		//获取4通道PID采集通道
#define Get_Set_Temp         			0x0D    //读取设定温度（4字节：先老化温度、后降温温度）
#define Get_PID_EN_4CH       			0x0E    // 读PID使能（AB 07 11 | P1 | P2 | P3 | 校验）
// 串口指令：读取区域状态数组
#define Get_Area_State      			0x0F    // 读区域状态（AB 07 11 | S1 | S2 | S3 | 校验）
#define Set_PWM_Max_Scale   			0x10  // 设置PWM最大量程指令码
#define Get_PWM_Max_Scale   			0x11  // 读取PWM最大量程指令码（可选，建议配套实现）
#define Get_ERR_FLAG    				0x20		//读取错误状态
#define Get_Single_Temp     			0x13    // 获取单个弹头温度
#define Get_MB_Temp       				0x14    // 获取主板温度
#define SetPF_Temp       				0x15    // 设置排风温度

// ---------- 新增逻辑：主动上报 ----------
#define CMD_UP_BTN_STATE      0xF0    // 按键状态变化上报：AA 06 F0 | ch | 按键值 | 校验
#define CMD_UP_DOOR_STATE     0xF1    // 关门状态变化上报：AA 06 F1 | ch | 值 | 校验（ch:0/1/2=层, 值:0=没关 1=已关）
#define CMD_UP_ACK            0xF8    // 上位机应答：AA 05 01 F8 校验（收到即停止重发）
#define UP_REPORT_MAX         1       // 同一次变化只发 1 帧（改回 3 即可恢复重发）
#define UP_REPORT_GAP         1000    // 重发间隔（ms），仅 UP_REPORT_MAX>1 时有效
#define DOOR_DEBOUNCE_MS      200     // 关门状态需稳定多少 ms 才认为变化有效（消抖）
#define UP_BUS_IDLE_MIN       20      // 最近多少 ms 没收到上位机数据才允许上报（ms）
#define IAP_Reset						0xFA		//清除IAP标志位，并复位
#define Cmd_Forwarding					0xEE		//转发指令

// 串口指令：设置测温板个数
#define Set_BOARD_NUMB     				0x12		//设置测温板个数
//校准指令:
//#define Set_Calib_Offset    0x15    //	校准单通道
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
	SYS_OK								= 0x00,			//0 系统正常
	SYS_FAN1_ERR						= 0x01,			//1 1层风机过载错误
	SYS_FAN2_ERR						= 0x02,			//2 2层风机过载错误
	SYS_FAN3_ERR						= 0x03,			//3 3层风机过载错误
	SYS_PACK_ERR						= 0x04,			//4 心跳包异常
	SYS_SMOKE1_ERR						= 0x05,			//5 烟感1异常
	SYS_SMOKE2_ERR						= 0x06,			//6 烟感2异常
	SYS_SMOKE3_ERR						= 0x07,			//7 烟感3异常
	SYS_HEAT1_ERR						= 0x0A,     // 新增逻辑：10 1层加热过载
	SYS_HEAT2_ERR						= 0x0B,     // 新增逻辑：11 2层加热过载
	SYS_HEAT3_ERR						= 0x0C,     // 新增逻辑：12 3层加热过载
	SYS_ESTOP_ERR					= 0x08,     // 新增逻辑（1201 IO）：急停（X00）；上位机需同步映射
	SYS_LOAD_FAN_ERR				= 0x09,     // 新增逻辑（1203 IO）：负载风机过载（X20）
} TEMP_ERR;
// -------------------------- 串口响应码 --------------------------
typedef enum
{
	RESPONSE_Correct					=	0x01,			//命令正确
	RESPONSE_Error						=	0x02,   	//命令错误
	RESPONSE_VoidCom					=	0x03,    	//命令无效
	RESPONSE_Void						=	0x55, 		//空应答
	RESPONSE_VoidCommand				=	0xFF,			//无效命令
	RESPONSE_VerifyError				=	0xAA,			//校验出错
	RESPONSE_OperationSuccess 			=	0x11,			//操作成功
	RESPONSE_OperationFail				=	0x22,			//操作失败
	RESPONSE_Busy						=	0x33,			//应答忙
}Ack;

// ********** 1. 定义安全门引脚标识（常量，用于数组初始化）**********
typedef enum
{
    SAFE_OUT_Y01 = 0,  // 对应PEout(2)
    SAFE_OUT_Y03 = 1,  // 对应PEout(0)
    SAFE_OUT_Y05 = 2   // 对应PBout(8)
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


// -------------------------- 区域状态枚举（0-空闲 / 1-老化中 / 2-降温中） --------------------------
typedef enum {
	  AREA_WAIT = 0,         // 0 - 空闲（双灯灭，门锁开）
	  AREA_RUN  = 1,         // 1 - 老化中（绿灯亮，门上锁，加热+热风机工作）
	  AREA_STOP = 2,         // 2 - 降温中（红灯亮，门保持上锁，排风机+风阀工作；降到 <= CoolPoint 自动回 0）
} Area_State_E;

// -------------------------- 按键/指示灯/电磁门映射宏 --------------------------
// 新增逻辑：按键 / 指示灯 / 门锁映射，只有 1/2/3 层（3 通道）
// 按键引脚映射：端口 + 引脚
#define START_BTN_PORT(ch)    ((ch)==0?GPIOE:(ch)==1?GPIOC:GPIOC)   //X01-E5 X03-C13 X05-C15
#define START_BTN_PIN(ch)     ((ch)==0?GPIO_PIN_5:(ch)==1?GPIO_PIN_13:GPIO_PIN_15)
#define STOP_BTN_PORT(ch)     ((ch)==0?GPIOE:(ch)==1?GPIOC:GPIOC)   //X02-E6 X04-C14 X06-C0
#define STOP_BTN_PIN(ch)      ((ch)==0?GPIO_PIN_6:(ch)==1?GPIO_PIN_14:GPIO_PIN_0)
// 指示灯/电磁门引脚
#define START_LED_PIN(ch)    ((ch)==0?9:(ch)==1?10:11)   //Y11 Y12 Y13 启动灯
#define STOP_LED_PIN(ch)     ((ch)==0?16:(ch)==1?17:18)  //Y20 Y21 Y22 停止灯
#define LOCK_PIN(ch)         ((ch)==0?1:(ch)==1?3:5)     //Y01 Y03 Y05 门锁

// -------------------- 新增逻辑：风阀 / 加热保护参数（1201 版 IO） --------------------
#define COOL_DEFAULT_TEMP       50.0f    //未下发降温温度时及上电默认的降温目标安全温度（℃）
#define COOL_HYST_C             1.0f     //降温回差（℃）：> CoolPoint+1℃开，<= CoolPoint关
#define HEAT_OT_MARGIN_C        10.0f    //加热超温停止阈值：实测温度 ≥ 设定温度 + 该值
/* 1201 版 IO 表：风阀为单路输出（Y30/Y31/Y32），原降温口的开/关双继电器、
   开/关限位、30s 到位超时、500ms 换向延时全部取消，故删除 DAMPER_* 宏。 */



// -------------------------- 按键参数宏 --------------------------
#define LONG_PRESS_TIME 2000  // 长按2秒（ms）
#define KEY_DEBOUNCE_TIME 20  // 按键消抖时间（ms）


// -------------------------- 全局变量声明 --------------------------
extern uint8_t SYS_Status;// 系统状态
extern Channel_Config_t ChannelConfig[MAX_PID_CHANNEL];// 通道配置（上3层=3）
extern uint8_t RX_Receive_State;// 串口接收完成标记
extern uint8_t TEMP_Receive_State;// 串口接收完成标记

extern bool Run_Status;// 运行状态/PID全局使能
extern bool PID_EN[MAX_PID_CHANNEL];     // 每层独立PID使能
extern float CoolPoint[MAX_PID_CHANNEL]; // 新增逻辑：每层降温温度（℃），达到即开降温口+排风
extern uint16_t NTCValue[128];// NTC原始ADC值（12通道）
extern uint16_t TempValue[128];
extern uint16_t TempValue_Avg[128];// 转换后温度值（0.01℃单位）
extern int16_t TempBoard_Calib[16][8];

extern uint16_t Temp_Array[8];
extern uint8_t PF_Temp;
extern uint8_t PID_Early[MAX_PID_CHANNEL];

// -------------------------- 全局变量声明 --------------------------
extern Area_State_E Area_State_Array[MAX_PID_CHANNEL];    // 区域运行/停止/解锁状态
extern bool Force_Unlock_State[MAX_PID_CHANNEL];          // 区域强制解锁状态（true=解锁）
extern uint32_t Stop_Key_Press_Time[MAX_PID_CHANNEL];     // 停止按钮按下计时
extern bool Stop_Key_State[MAX_PID_CHANNEL];              // 停止按钮当前状态（消抖后）

extern void    FLASH_PageErase(uint32_t PageAddress);

void Set_SafeOut(SafeOut_ID_t safe_id, bool state);
void Update_Area_Led(uint8_t ch);
void LED_Run(void);
/* 新增逻辑（1201 IO）：急停（X00）——按下三层全停+解门锁，锁存到上位机重新使能 */
bool E_Stop_Active(void);
bool E_Stop_Latched(void);
void E_Stop_Clear_Latch(void);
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
void Update_Area_Led(uint8_t ch);  // 指示灯更新函数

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

// ---------- 新增逻辑：主动上报接口 ----------
void Report_Button_Change(uint8_t ch, uint8_t btn_val);   // 按键状态变化 -> 排队上报
void Report_Door_Change(void);                            // 关门状态变化 -> 排队上报
uint8_t Door_Change_Ch(void);                             // 本次变化的层号
uint8_t Door_Change_Val(void);                            // 本次变化后的门状态
void Report_Process(void);                                // 主循环调用：发送/重发
void Report_Ack(void);                                    // 上位机应答 -> 停止重发
void Report_Start_Edge(uint8_t ch, bool pressed);         // 启动键上升沿检测
void RS485_Send_Read_Request(uint8_t target_addr);

void PT100_Channel_Init(void);
void PT100_Select_Channel(uint8_t channel);
void Get_All_Temp_To_Array(void);
#endif
