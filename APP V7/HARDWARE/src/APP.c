#include "APP.h"
#include "RTD_Driver.h"

/* 睿音老化柜 V7.0（单温区、外接1块485测温板：T0~T4 1~5层 + T5负载区 + T6/T7左右发热管） */

//V3.0 对应硬件TEMPT100-MAA ，可扩展温控板，视源屏老化柜用
//V4.0 视源贴合屏老化柜
//V4.1 打开心跳包，超时改为4，对应20S
//V4.2 增加温度校准，门锁和感应互锁
//V6.1（1201 IO）掌锐离线老化柜上3层：X00=急停；X20~X27 取消；Y30~Y32 改单路风阀
//V6.2（1208~1209）严格三状态、TIM8改2s、左右双门限位、超温110℃停机/断线10s报0x0D
//V6.3 新增：3 块外接测温板共 24 路独立温度补偿数组
//V7.0 睿音老化柜：单温区1路PID同步驱动加温1(Y26)/加温2(Y27)，默认T2反馈，T6/T7>=150℃独立切断对应发热管，
//     T5控制负载区排风扇(Y07)，风阀(Y01/Y02+X01/X02)与底部推杆(Y10/Y03+X06/X07)联动排风(风阀开到位才开Y06)，
//     安全门磁吸1/2(Y04/Y05)、门限位读取、三色灯与报警器(Y14~Y17)均开放由上位机控制，X00常闭急停，关闭温度拉平


char	ModuleDescriptor[]="RY_TEMP-CTL:V7.0 (%s %s)";
char	ModuleDescriptor1[]="RY_TEMP-CTL:V7.0";


// -------------------------- 全局变量定义（匹配APP.h声明） --------------------------
uint8_t SYS_Status = SYS_OK;                  // 系统状态
uint8_t SYS_RX_Data[100] = {0};              	// 串口接收缓冲区
uint8_t SYS_TX_Data[300] = {0};              	// 串口发送缓冲区
uint8_t RX_Receive_State = 0;                	// 串口接收完成标记
uint16_t NTCValue[128] = {0};                 // NTC原始ADC值（12通道）
uint16_t TempValue[128] = {0};
//滑动窗口平均算法
uint16_t TempValue_Avg[128] = {0};            // 滑动平均结果
uint16_t TempValue_Avg_temp[128] = {0};            // 测试
uint16_t TempValue_Buf[128][4] = {0};         // 每个通道4样本数组
uint8_t  TempValue_Idx[128] = {0};            // 4样本数组写入位置
uint8_t  TempValue_Cnt[128] = {0};            // 已填充的样本数

uint8_t SYS_UART_TimeOut = 0;                	// 串口接收超时计数器
bool Run_Status = false;     									// 运行状态/PID全局使能
bool PID_EN[MAX_PID_CHANNEL] = {false}; 			// 单温区PID使能（默认关闭）
bool Global_Superheat = false;               	// 全局超温标记（避免与通道成员重名）
uint8_t Heartbeat_Pack = 10;                  	// 心跳包超时计数器
uint8_t PF_Temp = 30;													// 负载区排风温度阈值（℃）
uint8_t PID_Early[MAX_PID_CHANNEL] = {5};							// PID刚启动计数

// ---------- 新增逻辑：主动上报状态 ----------
typedef struct
{
	uint8_t  type;       // 0=无, CMD_UP_BTN_STATE, CMD_UP_DOOR_STATE
	uint8_t  data[3];    // 上报数据（按键：ch,值；关门：S1,S2,S3）
	uint8_t  len;        // 数据长度
	uint8_t  retry;      // 已发送次数
	uint8_t  acked;      // 1=已收到应答
	uint32_t last_tx;    // 上次发送时间
} Report_Task_t;

static Report_Task_t Report_Task = {0, {0}, 0, 0, 0, 0};

// 新增逻辑：上报待发表（方案A）——每路一个待发标志 + 最新值，避免单槽覆盖丢事件
// 0~2 = 1~3层按键（F0），3~5 = 1~3层关门（F1）
#define REPORT_SLOT_NUM   (MAX_PID_CHANNEL * 2)
static uint8_t Report_Pending[REPORT_SLOT_NUM] = {0};   // 1=有待发
static uint8_t Report_Value[REPORT_SLOT_NUM]   = {0};   // 该路最新值
static uint8_t Report_Scan = 0;                         // 轮询起点，各路轮流发
static volatile uint32_t PC_Last_Rx_Tick = 0;   // 最近一次收到上位机字节的时间

// -------------------------- 全局变量 --------------------------
Area_State_E Area_State_Array[MAX_PID_CHANNEL] = {AREA_WAIT};
bool Force_Unlock_State[MAX_PID_CHANNEL] = {false};
uint32_t Stop_Key_Press_Time[MAX_PID_CHANNEL] = {0};
bool Stop_Key_State[MAX_PID_CHANNEL] = {false};
uint32_t PWM_MAX_SCALE[MAX_PID_CHANNEL] = {100}; 		// PWM最大比例（默认100%）
float CoolPoint[MAX_PID_CHANNEL] = {COOL_DEFAULT_TEMP}; // 降温目标安全温度（默认50℃）

// -------------------------- 测温板专用的接收变量 --------------------------
uint8_t TEMP_Receive_State = 0;                // 测温板串口接收完成标记
uint8_t TEMP_RX_Data[30] = {0}; 
uint8_t TEMP_RX_State = 0; 										// 0:等帧头, 1:等长度, 2:收数据
uint8_t TEMP_RX_TimeOut = 0; 									// 测温板接收超时计数器（TIM2中每10ms递减）
uint8_t Active_Board_Count = 1; 							// 睿音 V7.0：默认挂载 1 块外接测温板（T0~T7）
int16_t TempBoard_Calib[16][8] = {0};
uint8_t TempHeartbeat[8]={0};									//暂时开放8块板心跳包

/***********************************************************************************************
 * 版本记录
 * V1.0 首版试用

***********************************************************************************************/

// ********** 初始化单温区通道配置（睿音 V7.0：默认T2探头，同步控制安全门磁吸1/2与双路加温）**********
Channel_Config_t ChannelConfig[MAX_PID_CHANNEL] = {
    {PID_DEFAULT_TEMP_CH, SAFE_OUT_ALL, TIM_CHANNEL_1, false, false}
};
// ********** 安全门磁吸控制（Y04/Y05 已开放由上位机通过 0x01/0x02 指令控制，固件不自动改写）**********
void Set_SafeOut(SafeOut_ID_t safe_id, bool state)
{
	(void)safe_id;
	(void)state;
}
/***********************************************************************************************
	* 名    称: LED_Run()
	* 功    能: 指示灯运行
	* 入口参数: 无
	* 出口参数: 无
***********************************************************************************************/
void LED_Run()
{
	static uint32_t LED_CntTime = 0;
	if((uwTick - 300) >= LED_CntTime)
	{
		LED_CntTime = uwTick;
		LEDG = !LEDG;
	}
}

/***********************************************************************************************
 * 名    称: Test_Init()
 * 功    能: 测试初始化
 * 入口参数: 无
 * 出口参数: 无
***********************************************************************************************/
void Test_Init()
{
	uint8_t temp_buf[sizeof(PID_HandleTypeDef)] = {0};
	uint8_t ch = 0;
	ErrorStatus eeprom_status = ERROR;
	bool pid_param_valid = true;
	
	Y15 = 1;  																					// 黄灯亮起（初始化中）
	HAL_Delay(50);  																		// 硬件稳定延时
	__HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_1, 0);        // 初始化TIM8全部PWM输出为0（Y27 加温2）
	__HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_2, 0);        // Y26 加温1
	__HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_3, 0);
	__HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_4, 0);

	// 从EEPROM读取三通道PID参数
	eeprom_status = Read24Cxx((uint8_t *)PidCh,
														sizeof(PidCh),
														Device_Address,
														MAC_Address,
														_24C16_);

	// 校验读取结果：全0/全FF视为无效，初始化默认参数
	if (eeprom_status == SUCCESS)
	{
		for (ch = 0; ch < MAX_PID_CHANNEL; ch++)
		{
			uint8_t byte_valid = 0;
		
			memcpy(temp_buf, &PidCh[ch], sizeof(PID_HandleTypeDef));
			for (uint8_t i = 0; i < sizeof(PID_HandleTypeDef); i++)			// 检查参数是否全0或全FF
			{
				if (temp_buf[i] != 0x00 && temp_buf[i] != 0xFF)
				{
						byte_valid = 1;
						break;
				}
			}
			if (!byte_valid)
			{
				pid_param_valid = false;
				break;
			}
		}
	}
	else
	{
			pid_param_valid = false;
	}

	// 无效参数：初始化默认值并写入EEPROM
	if (!pid_param_valid)
	{
		#if APP_Debug
		RE = 1;
		printf("Test_Init: EEPROM PID Param Invalid, Init Default\r\n");
		RE = 0;
		#endif

		// 三通道PID默认参数初始化
		for (ch = 0; ch < MAX_PID_CHANNEL; ch++)
		{
			PidCh[ch].Proportion    = 15.0f;    // 比例增益
			PidCh[ch].Integral      = 0.2f;     // 积分增益
			PidCh[ch].Max_Integral  = 450.0f;   // 最大积分限幅
			PidCh[ch].Derivative    = 10.0f;    // 微分增益
			PidCh[ch].MaxError      = 6.0f;     // 最大误差阈值
			PidCh[ch].MinError      = 1.0f;     // 最小误差阈值
			PidCh[ch].PT100_Chan    = PID_DEFAULT_TEMP_CH; // 默认PID采集通道：T2（3层温度探头）
			// 误差相关清零
			PidCh[ch].NowError      = 0.0f;
			PidCh[ch].LastError     = 0.0f;
			PidCh[ch].PrevError     = 0.0f;
			PidCh[ch].SumError      = 0.0f;
			PidCh[ch].dError        = 0.0f;
		}

		// 写入默认参数到EEPROM
		Write24Cxx((uint8_t *)PidCh,
							 sizeof(PidCh),
							 Device_Address,
							 MAC_Address,
							 _24C16_);
	}
	else
	{
		// 有效参数：清零误差（避免残留），并校验 V7.0 PID 探头通道范围（T0~T4，越界则恢复默认 T2）
		for (ch = 0; ch < MAX_PID_CHANNEL; ch++)
		{
				if (PidCh[ch].PT100_Chan > TEMP_CH_LAYER5)
				{
					PidCh[ch].PT100_Chan = PID_DEFAULT_TEMP_CH;
				}
				ChannelConfig[ch].PT100_Chan = PidCh[ch].PT100_Chan;
				PidCh[ch].NowError  = 0.0f;
				PidCh[ch].LastError = 0.0f;
				PidCh[ch].PrevError = 0.0f;
				PidCh[ch].SumError  = 0.0f;
		}

		#if APP_Debug
		RE = 1;
		printf("Test_Init: EEPROM PID Param Load Success\r\n");
		RE = 0;
		#endif
	}

	// 初始化通道配置到EEPROM
	Write24Cxx((uint8_t *)&ChannelConfig,
						 sizeof(ChannelConfig),
						 Device_Address,
						 MAC_Address + sizeof(PidCh),
						 _24C16_);
						 
		// 读取并校验PWM_MAX_SCALE
	for (ch = 0; ch < MAX_PID_CHANNEL; ch++)
	{
		eeprom_status = Read24Cxx((uint8_t *)&PWM_MAX_SCALE[ch],
															sizeof(uint32_t),
															Device_Address,
															MAC_Address + sizeof(PidCh) + sizeof(ChannelConfig) + ch*4,
															_24C16_);
		
		if (eeprom_status != SUCCESS || PWM_MAX_SCALE[ch] > PWM_MAX_SCALE_HARD_LIMIT || PWM_MAX_SCALE[ch] == 0)				// 校验：读取失败 或 值超过硬件上限 → 重置为默认值100
		{
			PWM_MAX_SCALE[ch] = PWM_MAX_SCALE_DEFAULT;
			#if APP_Debug
			// RE = 1;
			printf("Test_Init: PWM_MAX_SCALE[%d] invalid, reset to %d\r\n", ch, PWM_MAX_SCALE_DEFAULT);
			// RE = 0;
			#endif
			
			// 将默认值写回EEPROM
			Write24Cxx((uint8_t *)&PWM_MAX_SCALE[ch],
								 sizeof(uint32_t),
								 Device_Address,
								 MAC_Address + sizeof(PidCh) + sizeof(ChannelConfig) + ch*4,
								 _24C16_);
		}
	}				 
	Read24Cxx(&Active_Board_Count, 1, Device_Address, BOARD_COUNT_EEPROM_ADDR, _24C16_);			//读取测温板数量
	if(Active_Board_Count == 0 || Active_Board_Count > 16) 
		Active_Board_Count = 1;
	Y15 = 0;  																					// 黄灯熄灭（初始化完成）
}

/***********************************************************************************************
 * 名    称: System_Command()
 * 功    能: 系统接收处理
 * 入口参数: 无
 * 出口参数: 无
***********************************************************************************************/

void System_Command(void)
{
// 局部变量统一定义
    uint8_t  cmd = SYS_RX_Data[3];
    uint8_t  resp_code = RESPONSE_OperationSuccess;
    uint8_t  Data[10] = {0};
    uint8_t  TempBuffer[100] = {0};
    char     *StrBuf = (char *)TempBuffer;
    uint16_t TemData[12] = {0};
    uint8_t  *pid_data_ptr = NULL;
    uint8_t  ch = 0, i = 0;
    ErrorStatus eeprom_status = ERROR;

    // 新增逻辑：先保存报文长度。原代码多处 break 会把 SYS_RX_Data[1] 的值写坏
    //           （越界时 break 前没有把长度 bytes 存下来），导致 0x07 越界后完全无应答。
    uint8_t  bytes = SYS_RX_Data[1];

    // 基础校验：数据包最小长度（头+长+指令+校验位）
    if (bytes < 4)
    {
        Return_OperateState(&huart3, RESPONSE_VoidCom);
        RX_Receive_State = 0;
        memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
        return;
    }
	if(SYS_RX_Data[2] == 1)			//地址为1就处理，其他地址就转发
	{
	switch(cmd)
	{
		//读版本
		case Info_Query:
			sprintf(StrBuf,ModuleDescriptor,__DATE__,__TIME__);				
			Return_DataFrame(&huart3,(uint8_t*)StrBuf,strlen(StrBuf));
			break;
		
		//设置全部输出Y
		case Set_All_Out_Y:
			 if (bytes < (4 + 4))
            {
                resp_code = RESPONSE_VoidCom;
                break;
            }
			Set_All_IO_OUT(&SYS_RX_Data[4]);			
				Return_OperateState(&huart3, resp_code);
			break;		
						
		//设置单个输出Y
		case Set_One_Out_Y:
			if (SYS_RX_Data[4] >= 40 || SYS_RX_Data[5] > 1)
			{
					resp_code = RESPONSE_VoidCom;
					break;
			}
			Set_One_IO_OUT(SYS_RX_Data[4], SYS_RX_Data[5]);
			Return_OperateState(&huart3, resp_code);
			break;	

		//读取输出Y
		case Get_Out_Y:
			Get_Out_IO(Data);
			Return_DataFrame(&huart3,Data,4);
			RX_Receive_State = 0;
      memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
			break;
		
		//读取输入X
		case Get_In_X:
			Get_In_IO(Data);
			Return_DataFrame(&huart3,Data,3);
      RX_Receive_State = 0;
      memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
			break;	
		
	// 核心修改：设置PID采集通道时，同步更新PidCh的PT100_Chan
		case Set_NTC_PID_Chanle:
			ch = SYS_RX_Data[4];
			// 校验：兼容4通道上位机（0为真实温区，1~3虚拟应答成功）
			if (ch >= PROTO_COMPAT_CHANNELS || SYS_RX_Data[5] >= PT100_MAX_CHANNEL)
			{
					Return_OperateState(&huart3, RESPONSE_VoidCom);
					break;
			}
			if (ch >= MAX_PID_CHANNEL)
			{
					Return_OperateState(&huart3, RESPONSE_OperationSuccess);
					break;
			}
			// 临界区保护：同步修改两个结构体的采集通道（避免中断干扰）
			__disable_irq();
			ChannelConfig[ch].PT100_Chan = SYS_RX_Data[5];
			PidCh[ch].PT100_Chan = SYS_RX_Data[5]; // 关键：同步更新PID参数中的通道
			__enable_irq();

			// 写入EEPROM（先写ChannelConfig，再写对应通道的PID参数）
				eeprom_status = Write24Cxx((uint8_t *)&ChannelConfig[ch],
																sizeof(Channel_Config_t),
																Device_Address,
																MAC_Address + sizeof(PidCh) + ch * sizeof(Channel_Config_t),
																_24C16_);
			if (eeprom_status != SUCCESS)
			{
					resp_code = RESPONSE_OperationFail;
					break;
			}
			// 单独写入修改后的PID通道参数（避免重写整个PidCh数组）
			eeprom_status = Write24Cxx((uint8_t *)&PidCh[ch],
																sizeof(PID_HandleTypeDef),
																Device_Address,
																MAC_Address + ch * sizeof(PID_HandleTypeDef),
																_24C16_);
			if (eeprom_status != SUCCESS) 
				resp_code = RESPONSE_OperationFail;
			Return_OperateState(&huart3, resp_code);
      break;
																			
		case Get_All_Temp: 				//获取所有温度值     收到 PC 查询， TempValue 发保存的温度数据
            Return_DataFrame(&huart3, (uint8_t*)TempValue_Avg, Active_Board_Count * 16);
            
            RX_Receive_State = 0;
            memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
            break;

		case Get_MB_Temp:					//获取主板温度
            Return_DataFrame(&huart3, (uint8_t*)Temp_Array, 16);
            
            memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
            break;		
		
		case SetPF_Temp:
			PF_Temp = SYS_RX_Data[4];
			Return_OperateState(&huart3, resp_code);
		break;
		
			//读取单通道
		case Get_Single_Temp:
		{
			uint8_t board_addr = SYS_RX_Data[4];
			uint8_t channel    = SYS_RX_Data[5];
			uint8_t idx = board_addr * 8 + channel;
			if (board_addr >= Active_Board_Count || channel >= 8 || idx >= PT100_MAX_CHANNEL)
			{
				resp_code = RESPONSE_VoidCom;
				Return_OperateState(&huart3, resp_code);
			}
			else
			{
				TemData[0] = TempValue_Avg[idx];
				Return_DataFrame(&huart3, (uint8_t*)TemData, 2);
			}
			RX_Receive_State = 0;
			memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
			break;
		}
		
		// 上位机设置当前启用的测温板数量
		case Set_BOARD_NUMB: 
		{
		    uint8_t set_count = SYS_RX_Data[4]; 
		    // 最多 16 块板子 
		    if (set_count > 0 && set_count <= 16) 
		    {
		        Active_Board_Count = set_count;

				Write24Cxx(&set_count, 1, Device_Address, BOARD_COUNT_EEPROM_ADDR, _24C16_);
		        // 调用 Write24Cxx 把 Active_Board_Count 存入 EEPROM
		        resp_code = RESPONSE_OperationSuccess;
		    }
		    else resp_code = RESPONSE_VoidCom;
		    Return_OperateState(&huart3, resp_code);
		    break;
		}
		
		
		// 新增逻辑：0x07 同时设置老化温度和降温温度（带安全范围校验）
		case Set_Temp:
		{
			uint16_t aging_raw = 0;
			uint16_t cool_raw  = 0;
			float new_set      = 0.0f;
			float new_cool     = COOL_DEFAULT_TEMP;

			ch = SYS_RX_Data[4];
			if (ch >= PROTO_COMPAT_CHANNELS || bytes < (4 + 2))
			{
					Return_OperateState(&huart3, RESPONSE_VoidCom);
					break;
			}
			if (ch >= MAX_PID_CHANNEL)
			{
					Return_OperateState(&huart3, RESPONSE_OperationSuccess);
					break;
			}
			// 第 1 个温度：老化温度（0.1℃），安全范围 10.0℃ ~ 110.0℃
			aging_raw = ((SYS_RX_Data[5] << 8) & 0xFF00) | (SYS_RX_Data[6] & 0x00FF);
			new_set   = (float)aging_raw / 10.0f;
			if (new_set < 10.0f || new_set > 110.0f)
			{
					Return_OperateState(&huart3, RESPONSE_VoidCom);
					break;
			}

			if (bytes >= (4 + 6))          // 帧里带了第 2 个温度
			{
				// 第 2 个温度：降温温度（0.1℃），安全范围 10.0℃ ~ 90.0℃
				cool_raw = ((SYS_RX_Data[7] << 8) & 0xFF00) | (SYS_RX_Data[8] & 0x00FF);
				new_cool = (float)cool_raw / 10.0f;
				if (new_cool < 10.0f || new_cool > 90.0f)
				{
						Return_OperateState(&huart3, RESPONSE_VoidCom);
						break;
				}
			}

			__disable_irq();
			SetPoint[ch]  = new_set;
			CoolPoint[ch] = new_cool;
			__enable_irq();
			Return_OperateState(&huart3, resp_code);
			break;
		}

				// 新增逻辑：0x0D 返回 4 字节（先老化温度、后降温温度）
				case Get_Set_Temp:
					{
					ch = SYS_RX_Data[4];
					uint8_t set_temp_buf[4] = {0};              // 老化温度 2 字节 + 降温温度 2 字节
					uint16_t aging_temp = 0, cool_temp = 0;     // 0.1℃ 单位
				 // 1. 合法性校验：兼容4通道上位机轮询（ch=1~3返回0，防上位机超时）
						if (ch >= PROTO_COMPAT_CHANNELS)
						{
								resp_code = RESPONSE_VoidCom;
								Return_OperateState(&huart3, resp_code);
								RX_Receive_State = 0;
								memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
								break;
						}
						if (ch >= MAX_PID_CHANNEL)
						{
								Return_DataFrame(&huart3, set_temp_buf, 4);
								RX_Receive_State = 0;
								memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
								break;
						}
		
						// 2. 临界区保护读取（℃ → 0.1℃）
						__disable_irq();
						aging_temp = (uint16_t)(SetPoint[ch] * 10.0f);
						cool_temp  = (uint16_t)(CoolPoint[ch] * 10.0f);
						__enable_irq();
		
						// 3. 返回 4 字节：先老化温度，后降温温度（低字节在前，与原 0x0D 一致）
						set_temp_buf[0] = (uint8_t)(aging_temp & 0x00FF);
						set_temp_buf[1] = (uint8_t)((aging_temp >> 8) & 0x00FF);
						set_temp_buf[2] = (uint8_t)(cool_temp & 0x00FF);
						set_temp_buf[3] = (uint8_t)((cool_temp >> 8) & 0x00FF);
						Return_DataFrame(&huart3, set_temp_buf, 4);
		
						// 4. 复位接收状态
						RX_Receive_State = 0;
						memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
						break;
					}

		//控制指定区域的PID_EN
//		case Set_PID_EN:
//			 // 校验通道号（0~3）和使能状态（0/1）合法性
//			 ch = SYS_RX_Data[4];
//			 if (ch >= 4 || SYS_RX_Data[5] > 1)
//			 {
//				resp_code = RESPONSE_VoidCom;
//				break;
//			 }
//			 // 临界区保护修改指定通道的PID使能
//			 __disable_irq();
//			 PID_EN[ch] = (bool)(SYS_RX_Data[5] != 0);
//			 __enable_irq();
//			 Return_OperateState(&huart3, resp_code);
//			 break;
			
		// 控制指定区域的PID_EN
			
			
	//控制指定区域的PID_EN
		case Set_PID_EN:
		{ // 校验通道号（兼容4通道上位机：ch=0真实控制，ch=1~3返回成功防批量使能报错）
			ch = SYS_RX_Data[4];
			if (ch >= PROTO_COMPAT_CHANNELS || SYS_RX_Data[5] > 1)
			{
					Return_OperateState(&huart3, RESPONSE_VoidCom);
					break;
			}
			if (ch >= MAX_PID_CHANNEL)
			{
					Return_OperateState(&huart3, RESPONSE_OperationSuccess);
					break;
			}
			
			// 急停仍处于按下状态时拒绝启动加热，防止急停未松开就被误复位运行
			if ((SYS_RX_Data[5] != 0) && E_Stop_Active())
			{
					resp_code = RESPONSE_OperationFail;
					Return_OperateState(&huart3, resp_code);
					break;
			}

			// 临界区保护：防止中断（如TIM8）同时修改这些变量
			{
				bool was_en;
				__disable_irq();
				was_en = PID_EN[ch];
				PID_EN[ch] = (bool)(SYS_RX_Data[5] != 0);
				if (PID_EN[ch])
				{
						Power_Fault_Stop[ch]   = false; // 重新使能PID时清除掉电故障锁存
						Heater1_OT             = false; // 重新下发启动时解除发热管1超温锁存（若仍>=150℃会被立即再次切断）
						Heater2_OT             = false; // 重新下发启动时解除发热管2超温锁存
						E_Stop_Clear_Latch();           // 急停已松开时同步解除全局急停锁存
						SYS_Status = SYS_OK;             // 重新启动加热时清除已解除的历史错误码
				}
				else
				{
						// 停止加热时立即切断双路加温 PWM（Y26/Y27，不等2s TIM8周期）
						__HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_1, 0);
						__HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_2, 0);
						PidCh[ch].SumError = 0.0f;
				}
				PID_Early[ch] = 5;				//刚启动，赋初值
				Clear_Manual_Op_Lock(ch);

				// 同步刷新三状态：1-老化中 / 2-降温中（温度 > CoolPoint）/ 0-空闲（温度 <= CoolPoint）
				Update_Area_Cool_And_State(ch, was_en && !PID_EN[ch]);
				__enable_irq();
			}
			
			Return_OperateState(&huart3, resp_code);
		}
			break;
		
		
		//获取单区域PID通道温度
		case Get_PID_Temp:			
					ch = SYS_RX_Data[4];
            if (ch >= PROTO_COMPAT_CHANNELS)
            {
                Return_OperateState(&huart3, RESPONSE_VoidCom);
                RX_Receive_State = 0;
                memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
                break;
            }
            if (ch >= MAX_PID_CHANNEL || PidCh[ch].PT100_Chan >= PT100_MAX_CHANNEL)
            {
                TemData[0] = 0;
                Return_DataFrame(&huart3, (uint8_t*)TemData, 2);
                RX_Receive_State = 0;
                memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
                break;
            }
            TemData[0] = TempValue_Avg[PidCh[ch].PT100_Chan];
            Return_DataFrame(&huart3, (uint8_t*)TemData, 2);
            RX_Receive_State = 0;
            memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
            break;
						
						
		//获取指定区域PID参数设置
		case Get_PID_Data:
					ch = SYS_RX_Data[4];
            if (ch >= PROTO_COMPAT_CHANNELS)
            {
                Return_OperateState(&huart3, RESPONSE_VoidCom);
                RX_Receive_State = 0;
                memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
                break;
            }
            Return_DataFrame(&huart3, (uint8_t*)&PidCh[0], sizeof(PID_HandleTypeDef));
            RX_Receive_State = 0;
            memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
            break;
						
						
		//写入指定区域PID参数设置
		case Set_PID_Data:
					ch = SYS_RX_Data[4];
            if (ch >= PROTO_COMPAT_CHANNELS || bytes < ( sizeof(PID_HandleTypeDef)))
            {
                Return_OperateState(&huart3, RESPONSE_VoidCom);
                break;
            }
            if (ch >= MAX_PID_CHANNEL)
            {
                Return_OperateState(&huart3, RESPONSE_OperationSuccess);
                break;
            }
            // 临界区保护写入参数
            __disable_irq();
            pid_data_ptr = (uint8_t*)&PidCh[ch];
            for (i = 0; i < sizeof(PID_HandleTypeDef); i++)
            {
                pid_data_ptr[i] = SYS_RX_Data[5 + i];
            }
						 // 同步更新ChannelConfig的采集通道（保持双向一致）
            ChannelConfig[ch].PT100_Chan = PidCh[ch].PT100_Chan;
            // 清零误差
            PidCh[ch].NowError  = 0.0f;
            PidCh[ch].LastError = 0.0f;
            PidCh[ch].PrevError = 0.0f;
            PidCh[ch].SumError  = 0.0f;
            __enable_irq();
					// 写入EEPROM并校验（同时更新ChannelConfig）
            eeprom_status = Write24Cxx((uint8_t*)&PidCh[ch],
                                      sizeof(PID_HandleTypeDef),
                                      Device_Address,
                                      MAC_Address + ch * sizeof(PID_HandleTypeDef),
                                      _24C16_);
            if (eeprom_status != SUCCESS)
            {
                resp_code = RESPONSE_OperationFail;
                break;
            }
            // 修复：仅写入ChannelConfig当前通道，避免覆盖其他字段
            eeprom_status = Write24Cxx((uint8_t *)&ChannelConfig[ch],
                                      sizeof(Channel_Config_t),
                                      Device_Address,
                                      MAC_Address + sizeof(PidCh) + ch * sizeof(Channel_Config_t),
                                      _24C16_);
            if (eeprom_status != SUCCESS) resp_code = RESPONSE_OperationFail;
						Return_OperateState(&huart3, resp_code);
					break;
																			
																			
		// 读取区域状态数组（返回4字节兼容4通道上位机：S0为真实状态，S1~S3补0）
case Get_Area_State:
				{
					uint8_t state_data[PROTO_COMPAT_CHANNELS] = {0};
					__disable_irq();
					for(uint8_t i = 0; i < MAX_PID_CHANNEL; i++)
					{
							state_data[i] = (uint8_t)Area_State_Array[i];
					}
					__enable_irq();
					Return_DataFrame(&huart3, state_data, PROTO_COMPAT_CHANNELS);
					RX_Receive_State = 0;
					memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
					break;
				}				


				
		//读取错误状态	
		case Get_ERR_FLAG:
            Data[0] = SYS_Status;
            Return_DataFrame(&huart3, Data, 1);
            RX_Receive_State = 0;
            memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
						break;			
		//清除IAP标志位，并复位
		case IAP_Reset:
            if (IAP_Write_Appbin(FLASH_APP1_Status, Data, 2) != 0)
            {
                resp_code = RESPONSE_OperationFail;
                break;
            }
            resp_code = RESPONSE_OperationSuccess;
            HAL_Delay(10); // 确保响应发送完成
            __NVIC_SystemReset();
						Return_OperateState(&huart3, resp_code);
						break;	
		// 获取3个通道的PID采集通道（从EEPROM读取PidCh中的PT100_Chan）
		case Get_PID_Chanle_4CH:
		{
				// 临时变量：存储单个PID通道的配置（匹配PID_HandleTypeDef类型）
				PID_HandleTypeDef temp_pid_ch;
				// 标记：是否读取失败
				bool read_failed = false;

				// 循环读取4个PID通道的PT100_Chan（0~3通道）
				for(ch = 0; ch < MAX_PID_CHANNEL; ch++)
				{
						// 1. 从EEPROM读取当前通道的PID配置（地址规则与Set_PID_Data/Set_NTC_PID_Chanle一致）
						eeprom_status = Read24Cxx(
								(uint8_t*)&temp_pid_ch,                  // 接收缓冲区：单个PID通道配置
								sizeof(PID_HandleTypeDef),               // 读取长度：单个PID结构体大小
								Device_Address,                          // EEPROM设备地址
								MAC_Address + ch * sizeof(PID_HandleTypeDef), // 该通道PID配置的EEPROM起始地址
								_24C16_                                  // EEPROM型号
						);

						// 2. 校验读取结果：任一通道读取失败则标记整体失败
						if (eeprom_status != SUCCESS)
						{
								read_failed = true;
								break; // 终止循环，无需继续读取
						}

						// 3. 提取该通道的PT100采集通道号（结构体最后一个字段）
						Data[ch] = temp_pid_ch.PT100_Chan;
				}

				// 4. 根据读取结果返回响应
				if (read_failed)
				{
						// 读取失败：返回操作失败码
						resp_code = RESPONSE_OperationFail;
						Return_OperateState(&huart3, resp_code);
				}
				else
				{
						// 读取成功：返回4字节采集通道号（ch0真实，ch1~3为0，兼容4通道上位机）
						Return_DataFrame(&huart3, Data, PROTO_COMPAT_CHANNELS);
				}

				// 5. 复位接收状态，清空缓冲区（与原有逻辑统一）
				RX_Receive_State = 0;
				memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
				break;
		}


		// 获取4通道PID使能状态（返回4字节兼容4通道上位机：ch0真实，ch1~3为0）
		case Get_PID_EN_4CH:
		{
				memset(Data, 0, PROTO_COMPAT_CHANNELS);
				for (i = 0; i < MAX_PID_CHANNEL; i++)
				{
					Data[i] = (uint8_t)PID_EN[i];
				}
				Return_DataFrame(&huart3, Data, PROTO_COMPAT_CHANNELS);
				RX_Receive_State = 0;
				memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
				break;
		}
  
			// 设置PWM最大比例
		case Set_PWM_Max_Scale:
		{
				ch = SYS_RX_Data[4];
				if (ch >= PROTO_COMPAT_CHANNELS || bytes < (4 + 1)) 
				{
						Return_OperateState(&huart3, RESPONSE_VoidCom);
						break;
				}
				if (ch >= MAX_PID_CHANNEL)
				{
						Return_OperateState(&huart3, RESPONSE_OperationSuccess);
						break;
				}
				
				// 读取百分比值（1字节）
				uint32_t new_pwm_max = SYS_RX_Data[5];
				if (new_pwm_max > PWM_MAX_SCALE_HARD_LIMIT)
				{
						resp_code = RESPONSE_VoidCom;
						break;
				}
				
				// 临界区修改
				__disable_irq();
				PWM_MAX_SCALE[ch] = new_pwm_max;
				__enable_irq();
				
				// 写入EEPROM
				eeprom_status = Write24Cxx((uint8_t *)&PWM_MAX_SCALE[ch],
																	 sizeof(uint32_t),
																	 Device_Address,
																	 MAC_Address + sizeof(PidCh) + sizeof(ChannelConfig) + ch*4,
																	 _24C16_);
				if (eeprom_status != SUCCESS)
				{
						resp_code = RESPONSE_OperationFail;
				}
				
				Return_OperateState(&huart3, resp_code);
				break;
		}
        
		// 读取PWM最大比例
		case Get_PWM_Max_Scale:
		{
				ch = SYS_RX_Data[4];
				if (ch == 0xFF) // 读取所有通道（返回4字节兼容4通道上位机）
				{
						uint8_t pwm_data[PROTO_COMPAT_CHANNELS] = {0};
						__disable_irq();
						for (uint8_t i = 0; i < MAX_PID_CHANNEL; i++)
						{
								pwm_data[i] = (PWM_MAX_SCALE[i] > PWM_MAX_SCALE_HARD_LIMIT) ? 
															PWM_MAX_SCALE_HARD_LIMIT : (uint8_t)PWM_MAX_SCALE[i];
						}
						__enable_irq();
						Return_DataFrame(&huart3, pwm_data, PROTO_COMPAT_CHANNELS);
				}
				else if (ch < MAX_PID_CHANNEL) // 读取指定通道
				{
						uint8_t pwm_val = 0;
						__disable_irq();
						pwm_val = (PWM_MAX_SCALE[ch] > PWM_MAX_SCALE_HARD_LIMIT) ? 
											PWM_MAX_SCALE_HARD_LIMIT : (uint8_t)PWM_MAX_SCALE[ch];
						__enable_irq();
						
						Return_DataFrame(&huart3, &pwm_val, 1);
				}
				else if (ch < PROTO_COMPAT_CHANNELS)
				{
						uint8_t pwm_val = 0;
						Return_DataFrame(&huart3, &pwm_val, 1);
				}
				else
				{
						resp_code = RESPONSE_VoidCom;
						Return_OperateState(&huart3, resp_code);
				}
				
				RX_Receive_State = 0;
				memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
				break;
		}
		
		
//==========================测温板命令转发=========================

//		case Cmd_Forwarding:		//命令转发
//			RS485_Send(SYS_RX_Data,SYS_RX_Data[1]);		//转发接收到的指令
//		break;

//		case Set_Calib_Offset:		//
//		{
//			uint8_t  board  = SYS_RX_Data[4];
//			uint8_t  ch     = SYS_RX_Data[5];
//			uint16_t target = SYS_RX_Data[6] | (SYS_RX_Data[7] << 8);
//			if (board >= Active_Board_Count || ch >= 8)
//			{
//				resp_code = RESPONSE_VoidCom;
//				Return_OperateState(&huart3, resp_code);
//			}
//			else
//			{
//				RS485_Send_Calib_Request(board, ch, target);
//				Return_OperateState(&huart3, RESPONSE_OperationSuccess);
//			}
//			RX_Receive_State = 0;
//			memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
//			break;
//		}

//		
//		case Get_TempBoard_Calib:	// 0x16: query single board calibration	
//		{
//			uint8_t board = SYS_RX_Data[4];
//			if (board >= Active_Board_Count)
//			{
//				Return_OperateState(&huart3, RESPONSE_VoidCom);
//			}
//			else
//			{
//				Return_DataFrame(&huart3, (uint8_t*)&TempBoard_Calib[board][0], 16);
//			}
//			RX_Receive_State = 0;
//			memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
//			break;
//		}

//		
//		case Get_All_Calib:		// 0x18: query all calibration	
//		{
//			uint8_t buf[256];
//			uint16_t offset = 0;
//			for (uint8_t b = 0; b < Active_Board_Count; b++)
//			{
//				RS485_Send_Calib_Query(b);
//				HAL_Delay(50);
//				memcpy(&buf[offset], &TempBoard_Calib[b][0], 16);
//				offset += 16;
//			}
//			Return_DataFrame(&huart3, buf, offset);
//			RX_Receive_State = 0;
//			memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
//			break;
//		}

//		
//		case Calib_All_Channels:	// 0x19: batch calibrate all channels	
//		{
//			uint16_t target = SYS_RX_Data[4] | (SYS_RX_Data[5] << 8);
//			for (uint8_t b = 0; b < Active_Board_Count; b++)
//			{
//				for (uint8_t ch = 0; ch < 8; ch++)
//				{
//					RS485_Send_Calib_Request(b, ch, target);
//					HAL_Delay(20);
//				}
//				RS485_Send_Save_Calib(b);
//			}
//			Return_OperateState(&huart3, RESPONSE_OperationSuccess);
//			RX_Receive_State = 0;
//			memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
//			break;
//		}

//		
//		case Clear_All_Calib:	// 0x1A: clear all calibration	
//		{
//			for (uint8_t b = 0; b < Active_Board_Count; b++)
//			{
//				RS485_Send_Clear_Calib(b);
//				HAL_Delay(20);
//				RS485_Send_Save_Calib(b);
//				HAL_Delay(20);
//				for (uint8_t ch = 0; ch < 8; ch++)
//					TempBoard_Calib[b][ch] = 0;
//			}
//			Return_OperateState(&huart3, RESPONSE_OperationSuccess);
//			RX_Receive_State = 0;
//			memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
//			break;
//		}
		default :
			resp_code = RESPONSE_VoidCommand;
			Return_OperateState(&huart3, resp_code);
			break;			
	}
	}
	else		//不是自己的地址就转发出去
	{
		// 新增逻辑：转发必须走上位机所在的 485 总线（huart3），
		//           原用 RS485_Send 会发到 huart1（测温板专用），上位机永远收不到。
		PC485_Send(SYS_RX_Data, bytes);	//转发接收到的指令
	}
	    // 通用响应+状态复位
    RX_Receive_State = 0;
    memset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
}


/***********************************************************************************************
 * 名    称: Temp_Command()
 * 功    能: 系统接收处理
 * 入口参数: 无
 * 出口参数: 无
***********************************************************************************************/

void Temp_Command(void)
{
	uint8_t cmd = TEMP_RX_Data[3];
	uint8_t recv_addr = 0;

	switch(cmd)
	{
		case CMD_RECV_TEMP_BOARD:   // 0x30 温度板返回温度
			recv_addr = TEMP_RX_Data[2] & 0x0F;
			TempHeartbeat[recv_addr] = 30;
			Parse_Temp_Packet(TEMP_RX_Data, recv_addr);
			break;

		case CMD_RECV_CALIB_BOARD:  // 0x31 校准板
			Parse_TempBoard_Calib(TEMP_RX_Data);
			break;

		case IOEXP_CMD_SET_ALL_OUTPUT:
		case IOEXP_CMD_READ_INPUT:
		case IOEXP_CMD_READ_OUTPUT:
		case IOEXP_CMD_QUERY_INFO:
			IOExp_ParseResponse(TEMP_RX_Data, TEMP_RX_Data[1]);
			break;

		default:    // 其他指令转发给上位机
			PC485_Send(TEMP_RX_Data, TEMP_RX_Data[1]);
			break;
	}
}
	
//	switch(cmd)
//	{
//		case 0x30:
//			recv_addr = TEMP_RX_Data[2];
//			TempHeartbeat[recv_addr] = 3;			//更新心跳
//			Parse_Temp_Packet(TEMP_RX_Data, recv_addr);

//		break;
//		case 0x31:
//			Parse_TempBoard_Calib(TEMP_RX_Data);
//		break;		
//		default:
//		break;
//	}



/***********************************************************************************************
 * 名    称: Parse_Temp_Packet()
 * 功    能: 解析测温板发回的温度，根据板子地址映射到 TempValue 数组
 * 入口参数: rx_buf: 指向收到的 21 字节数据包的指针
 *           board_addr: 这包数据是几号板子发来的
 ***********************************************************************************************/

void Parse_Temp_Packet(uint8_t *rx_buf, uint8_t board_addr)
{
	uint8_t i = 0;
	
	// 计算在 TempValue 数组中的起始偏移量
	// 假设 0号板对应 TempValue[0~7]，1号板对应 TempValue[8~11]...
	uint8_t offset = board_addr * 8; 
	
	
	for(i = 0; i < 8; i++)			// 遍历解析 8 个通道的温度数据
	{
		if ((offset + i) < PT100_MAX_CHANNEL) // 限制最大只存入 12 个通道，防止数组越界导致单片机死机
		{
			uint8_t high_byte = rx_buf[4 + (i * 2)];
			uint8_t low_byte  = rx_buf[4 + (i * 2) + 1];
			
			// ====== 拼装测温板发来的温度值 ======
			// 帧格式: AB 15 [addr] 30 [ch0_hi][ch0_lo]...[ch7_hi][ch7_lo] [sum]
			// rx_buf[4+i*2]是高字节, rx_buf[5+i*2]是低字节, 拼成uint16(单位0.01℃)
			uint16_t raw = (high_byte << 8) | low_byte;
//			TempValue[offset + i] = raw;       // 原始值备份到TempValue

			// ====== 4点滑动平均滤波 ======
			// 每个通道保留最近4次读数取平均，新数据挤掉最旧的
			uint8_t idx = offset + i;             // 当前通道的全局索引(0~127)
			uint8_t p = TempValue_Idx[idx];       // 窗口写入位置(0~3循环, 指向最旧数据)
			TempValue_Buf[idx][p] = raw;          // 新样本覆盖最旧的格子
			TempValue_Idx[idx] = (p + 1) % 4;     // 指针+1, 到4回0, 下次覆盖下一个
			if (TempValue_Cnt[idx] < 4)           
			    TempValue_Cnt[idx]++;             // 计数+1, 用实际样本数做平均
			uint32_t s = 0;
			for (uint8_t n = 0; n < TempValue_Cnt[idx]; n++)
			    s += TempValue_Buf[idx][n];       // 窗口内所有样本求和
			TempValue_Avg[idx] = (uint16_t)(s / TempValue_Cnt[idx]); // 总和/样本数 = 平均值
		}
	}
	



#if 1 // V7.0 打开温度拉平
			if(board_addr < MAX_PID_CHANNEL)
			{
				uint8_t pid_idx = PidCh[board_addr].PT100_Chan;
				if((pid_idx / 8) == board_addr && TempValue_Avg[pid_idx] > 2000)
				{
					if((offset + 0 != pid_idx) && (TempValue_Avg[offset + 0] > 2000))		// 第0个
					{
						TempValue_Avg[offset + 0] = TempValue_Avg[offset + 0] - ((int32_t)TempValue_Avg[offset + 0] - (int32_t)TempValue_Avg[pid_idx]) / 2;
					}
					if((offset + 1 != pid_idx) && (TempValue_Avg[offset + 1] > 2000))		// 第1个
					{
						TempValue_Avg[offset + 1] = TempValue_Avg[offset + 1] - ((int32_t)TempValue_Avg[offset + 1] - (int32_t)TempValue_Avg[pid_idx]) / 2;
					}
					if((offset + 2 != pid_idx) && (TempValue_Avg[offset + 2] > 2000))		// 第2个
					{
						TempValue_Avg[offset + 2] = TempValue_Avg[offset + 2] - ((int32_t)TempValue_Avg[offset + 2] - (int32_t)TempValue_Avg[pid_idx]) / 2;
					}
					if((offset + 3 != pid_idx) && (TempValue_Avg[offset + 3] > 2000))		// 第3个
					{
						TempValue_Avg[offset + 3] = TempValue_Avg[offset + 3] - ((int32_t)TempValue_Avg[offset + 3] - (int32_t)TempValue_Avg[pid_idx]) / 2;
					}
					if((offset + 4 != pid_idx) && (TempValue_Avg[offset + 4] > 2000))		// 第4个
					{
						TempValue_Avg[offset + 4] = TempValue_Avg[offset + 4] - ((int32_t)TempValue_Avg[offset + 4] - (int32_t)TempValue_Avg[pid_idx]) / 2;
					}
				}
			}
#endif			
			

	
	
	
}

/***********************************************************************************************
 * 名    称: Poll_Temp_Boards()
 * 功    能: 根据上位机设定板子的数量，轮询测温板
 ***********************************************************************************************/
void Poll_Temp_Boards(void)
{
	static uint32_t last_poll_time = 0;
	static uint8_t current_addr = 0;

	if (Active_Board_Count == 0) return;	// 如果上位机设置数量为 0，说明不需要读温度，直接退出 

	if((uwTick - last_poll_time) >= 500) //  500ms 轮询下一个板子
	{
		last_poll_time = uwTick;
		if(current_addr >= Active_Board_Count) // 防止数量越界
		{
			current_addr = 0;										//地址从0开始
		}
		if(TempHeartbeat[current_addr] > 0)
			TempHeartbeat[current_addr]--;					//心跳减一
		RS485_Send_Read_Request(current_addr);  // 发送请求给当前地址
		current_addr++;													// 准备下一个地址	
		if(current_addr >= Active_Board_Count) 
		{
			current_addr = 0; // 轮完设定的数量，重头开始
		}
		
//		Get_All_Temp_To_Array();
		
	}
	for(int i=0;i<8;i++)	//8块板轮询,把没返回的数据清零
	{
		if(TempHeartbeat[i]==0)	//心跳为0，没有数据返回
		{
			for(int j=0;j<8;j++)
			{
				TempValue_Avg[i*8+j] = 0;	//将温度值清零
			}
		}
	}
}
///***********************************************************************************************
// * 名    称: CountALLTMP()
// * 功    能: 计算全部通道热电偶温度值
// * 入口参数: uint16_t adc	
// * 出口参数: 温度
//***********************************************************************************************/

//void CountALLTMP()
//{
//	uint8_t i= 0;
//	for(i = 0;i<PT100_MAX_CHANNEL;i++)
//	{
//		TempValue[i] = ContTMP(NTCValue[i]);
//	}
//}

///***********************************************************************************************
// * 名    称: ContTMP()
// * 功    能: 计算热电偶温度值
// * 入口参数: uint16_t adc	
// * 出口参数: 温度
//***********************************************************************************************/

//uint16_t ContTMP(uint16_t adc)
//{
//    if (adc == 0) return 0; // 避免除零错误

//    float rt = 0.0f, temp = 0.0f;
//    // 计算NTC电阻值（分压电路：NTC与10K电阻串联）
//    rt = (float)(4095 - adc) * NTC_RP_VALUE / (float)adc;
//    // 斯蒂文森公式计算温度（B值法）
//    temp = 1.0f / (1.0f/NTC_T2_VALUE + log(NTC_RP_VALUE/rt)/NTC_B_VALUE) - 273.15f;
//    // 转换为0.01℃单位（+0.5f用于四舍五入）
//    temp = (temp + 0.5f) * 100.0f;
//    return (uint16_t)temp;
//}


/***********************************************************************************************
 * 名    称: System_UART_Receiver()
 * 功    能: 系统串口接收,波特率115200 
 * 入口参数: 无	
 * 出口参数: 无
***********************************************************************************************/

void System_UART_Receiver(void)
{ 
	static uint8_t UART_RxIndx = 0,SysRecState = HEADER;
	uint8_t Data,i,CheckSum = 0;
	if(__HAL_UART_GET_FLAG(&huart3,UART_FLAG_RXNE))
	{
		__HAL_UART_CLEAR_FLAG(&huart3,UART_FLAG_RXNE);
		Data = (uint8_t)huart3.Instance->DR;
		PC_Last_Rx_Tick = uwTick;               // 新增逻辑：记录最近收到上位机数据的时间
		if(SYS_UART_TimeOut == 0)
		{
			UART_RxIndx = 0;
			SysRecState = HEADER;
		}
		if(RX_Receive_State != 0)		//如有待处理数据或校验错应答，则不继续
		{
			UART_RxIndx = 0;
			SysRecState = HEADER;	
		}
		else
		{
			switch(SysRecState)
			{
				case HEADER:
					if(Data == 0xAA)
					{
						UART_RxIndx = 0;
						CheckSum = 0;						
						SYS_UART_TimeOut = 5;
						SYS_RX_Data[UART_RxIndx++] = Data;
						SysRecState = PACKAGELENGTH;
					}
					else SysRecState = HEADER;
					break;
				case PACKAGELENGTH:
					if(Data > 3 && Data <= sizeof(SYS_RX_Data))
					{
						SYS_UART_TimeOut = 5;
						SYS_RX_Data[UART_RxIndx++] = Data;
						SysRecState = COMMANDDATD;
					}
					else SysRecState = HEADER;
					break;
				case COMMANDDATD:
					if(UART_RxIndx<SYS_RX_Data[1]-1)
					{
						SYS_UART_TimeOut = 5;
						SYS_RX_Data[UART_RxIndx++] = Data;
					}
					else
					{
						SYS_RX_Data[UART_RxIndx++] = Data;
						CheckSum = 0;
						for(i = 0;i<UART_RxIndx-1;i++)
						{
							CheckSum += SYS_RX_Data[i];
						}
						if(CheckSum == SYS_RX_Data[UART_RxIndx-1])
						{
							// 新增逻辑：ACK 帧（AA 05 01 F8 校验）直接处理，不进命令队列
							if(SYS_RX_Data[3] == CMD_UP_ACK)
							{
								Report_Ack();
								Heartbeat_Pack = 10;
							}
							else
							{
								RX_Receive_State = 1;
								Heartbeat_Pack = 10;
							}
							if(SYS_Status == SYS_PACK_ERR)
							{
								SYS_Status = SYS_OK; // 通讯恢复自动清除心跳超时状态
							}
							UART_RxIndx = 0;
						}
						else
						{
							// 校验错只置标志，交由主循环发应答（严禁在中断内调用含 HAL_Delay 的发送函数）
							RX_Receive_State = 2;
							UART_RxIndx = 0;
						}
						SysRecState = HEADER;
					}
					break;
			}
		}
	}	
}


/***********************************************************************************************
 * 名    称: TempBoard_UART_Receiver()
 * 功    能: 系统串口接收,波特率115200 
 * 入口参数: 无	
 * 出口参数: 无
***********************************************************************************************/

void TempBoard_UART_Receiver(void)
{
	static uint8_t UART_RxIndx = 0,SysRecState = HEADER;	
	uint8_t Data,i,CheckSum = 0;
	
//    static uint8_t rx_idx = 0;
//    uint8_t Data;
//    uint8_t CheckSum = 0;

    if(__HAL_UART_GET_FLAG(&huart1, UART_FLAG_RXNE))
    {
        __HAL_UART_CLEAR_FLAG(&huart1, UART_FLAG_RXNE);
        Data = (uint8_t)huart1.Instance->DR;
        if(TEMP_RX_TimeOut == 0)
        {
            UART_RxIndx = 0;
            SysRecState = HEADER;
        }
				if(TEMP_Receive_State == 1)		//如有待处理数据，则不继续
				{
					UART_RxIndx = 0;
					SysRecState = HEADER; 
				}
				else
				{
					switch(SysRecState)
					{
						case HEADER:
							if(Data == 0xAB)
							{
								UART_RxIndx = 0;
								CheckSum = 0; 					
								TEMP_RX_TimeOut = 5;
								TEMP_RX_Data[UART_RxIndx++] = Data;
								SysRecState = PACKAGELENGTH;
							}
							else SysRecState = HEADER;
							break;
						case PACKAGELENGTH:
							if(Data > 3 && Data <= sizeof(TEMP_RX_Data))
							{
								TEMP_RX_TimeOut = 5;
								TEMP_RX_Data[UART_RxIndx++] = Data;
								SysRecState = COMMANDDATD;
							}
							else SysRecState = HEADER;
							break;
						case COMMANDDATD:
							if(UART_RxIndx<TEMP_RX_Data[1]-1)
							{
								TEMP_RX_TimeOut = 5;
								TEMP_RX_Data[UART_RxIndx++] = Data;
							}
							else
							{
								TEMP_RX_Data[UART_RxIndx++] = Data;
								CheckSum = 0;
								for(i = 0;i<UART_RxIndx-1;i++)
								{
									CheckSum += TEMP_RX_Data[i];
								}
								if(CheckSum == TEMP_RX_Data[UART_RxIndx-1])		//数据校验
								{
									TEMP_Receive_State = 1;    // 只置标志位, 主循环中 Temp_Command() 处理
								}
								UART_RxIndx = 0;
							SysRecState = HEADER;
							}
							break;
					}
				}
    }


//    if(__HAL_UART_GET_FLAG(&huart1, UART_FLAG_RXNE))
//    {
//        __HAL_UART_CLEAR_FLAG(&huart1, UART_FLAG_RXNE);
//        Data = (uint8_t)huart1.Instance->DR;
//        if(TEMP_RX_TimeOut == 0)
//        {
//            rx_idx = 0;
//            TEMP_RX_State = 0;
//        }
//        switch(TEMP_RX_State)
//        {
//            case 0: /*  0xAB */
//                if(Data == 0xAB)
//                {
//                    rx_idx = 0;
//                    TEMP_RX_Data[rx_idx++] = Data;
//                    TEMP_RX_State = 1;
//                    TEMP_RX_TimeOut = 5;
//                }
//                break;
//            case 1: 
//                if(Data == 21)
//                {
//                    TEMP_RX_Data[rx_idx++] = Data;
//                    TEMP_RX_State = 2;
//                    TEMP_RX_TimeOut = 5;
//                }
//                else
//                {
//                    TEMP_RX_State = 0;
//                }
//                break;
//            case 2: /*  */
//                TEMP_RX_Data[rx_idx++] = Data;
//                TEMP_RX_TimeOut = 5;
//                if(rx_idx >= 21)
//                {
//                    for(int i = 0; i < 20; i++)
//                    {
//                        CheckSum += TEMP_RX_Data[i];
//                    }
//                    if((CheckSum == TEMP_RX_Data[20]) && (TEMP_RX_Data[3] == 0x30))
//                    {
//                        uint8_t recv_addr = TEMP_RX_Data[2];
//                        Parse_Temp_Packet(TEMP_RX_Data, recv_addr);
//                    }
//                    else if((CheckSum == TEMP_RX_Data[20]) && (TEMP_RX_Data[3] == 0x31))
//                    {
//                        Parse_TempBoard_Calib(TEMP_RX_Data);
//                    }
//                    TEMP_RX_State = 0;
//                }
//                break;
//        }
//    }
}




/***********************************************************************************************
 * 名    称: Return_OperateState()
 * 功    能: 返回操作状态
 * 入口参数: uint8_t RetComd
 *					 USART_TypeDef* USARTx	
 * 出口参数: 无
***********************************************************************************************/

void Return_OperateState(UART_HandleTypeDef *huart,uint8_t RetComd)
{		 
	uint8_t	CheckSum=0;
	SYS_TX_Data[0] = 0xAB;					//发送头码
	SYS_TX_Data[1] = 0x04;
	SYS_TX_Data[2] = RetComd;	
  // 填充3个通道的PID_EN状态（1=使能，0=关闭）
//  SYS_TX_Data[3] = (uint8_t)PID_EN[0];
//  SYS_TX_Data[4] = (uint8_t)PID_EN[1];
//  SYS_TX_Data[5] = (uint8_t)PID_EN[2];
//  SYS_TX_Data[6] = (uint8_t)PID_EN[3];	
	CheckSum = SYS_TX_Data[1] + SYS_TX_Data[2];
  SYS_TX_Data[3] = CheckSum;
	RE2 = 1;
	HAL_Delay(10);
	HAL_UART_Transmit(huart, SYS_TX_Data, 0x04, 200);
	RE2 = 0;	
}

/***********************************************************************************************
 * 名    称: Return_DataFrame()
 * 功    能: 返回数据信息
 * 入口参数: uint8_t* SourceBuffer
 *					 uint8_t DataLength
 *					 USART_TypeDef* USARTx
 * 返 回 值: 无
 * 说    明: 无
***********************************************************************************************/

void Return_DataFrame(UART_HandleTypeDef *huart,uint8_t* SourceBuffer,uint8_t DataLength)
{		 
	uint8_t	i,TempDataLength,CheckSum=0;
	TempDataLength = DataLength+4;
 					
	SYS_TX_Data[0] = 0xAB;					//发送头码
	CheckSum += TempDataLength;
	SYS_TX_Data[1] = TempDataLength;	
	CheckSum += RESPONSE_OperationSuccess;
	SYS_TX_Data[2] = RESPONSE_OperationSuccess;
	// 复制用户数据（温度、参数等）
   for(i=0;i<DataLength;i++)
     {                          
        SYS_TX_Data[i+3] = *SourceBuffer;
        SourceBuffer++;
      }
   // 计算校验和（所有字段累加）
    CheckSum = SYS_TX_Data[1] + SYS_TX_Data[2];
		for(i=0;i<DataLength;i++)
		{
						CheckSum += SYS_TX_Data[i+3];
		}
		SYS_TX_Data[TempDataLength-1] = (uint8_t)(CheckSum & 0xFF); // 校验和字段（取低 8 位，累加超过 0xFF 也正确）
		RE2 = 1;
		HAL_Delay(10);
		HAL_UART_Transmit(huart, SYS_TX_Data, TempDataLength, 200);
		RE2 = 0;
}

//向测温板转发数据
void RS485_Send(uint8_t* Data,uint8_t Len)
{
	RE1 = 1;
	HAL_Delay(10);
	HAL_UART_Transmit(&huart1, Data, Len, 100);
	while(__HAL_UART_GET_FLAG(&huart1, UART_FLAG_TC) == RESET);
	RE1 = 0;
	
}
/* ==================== 新增逻辑：按键 / 关门状态主动上报 ====================
   帧头：AA（主动上报专用），格式 AA 06 F0 ch 值 校验 / AA 06 F1 ch 值 校验
   规则：检测到状态变化 -> 发 1 帧（UP_REPORT_MAX=1，不重发）。 */
static void Report_Send(uint8_t type, const uint8_t *data, uint8_t len)
{
	uint8_t tx[8];
	uint8_t i, sum = 0;

	tx[0] = 0xAA;                    // 主动上报帧头固定 AA
	tx[1] = (uint8_t)(len + 4);      // 头+长+指令+数据+校验
	tx[2] = type;
	for(i = 0; i < len; i++)
	{
		tx[3 + i] = data[i];
	}
	for(i = 0; i < (uint8_t)(len + 3); i++)
	{
		sum += tx[i];
	}
	tx[3 + len] = sum;

	PC485_Send(tx, (uint8_t)(len + 4));
}

/* 把一条待发数据装入发送任务（Report_Process 内部调用） */
static void Report_Load(uint8_t type, const uint8_t *data, uint8_t len)
{
	Report_Task.type    = type;
	Report_Task.len     = len;
	Report_Task.retry   = 0;
	Report_Task.acked   = 0;
	Report_Task.last_tx = 0;
	for(uint8_t i = 0; i < len && i < 3; i++)
	{
		Report_Task.data[i] = data[i];
	}
}

void Report_Button_Change(uint8_t ch, uint8_t btn_val)
{
	if(ch >= MAX_PID_CHANNEL) return;

	// 新增逻辑：只记待发标志和最新值，由 Report_Process 依次发送
	Report_Value[ch]   = btn_val;                 // 1=启动 2=停止
	Report_Pending[ch] = 1;
}

void Report_Door_Change(void)
{
	uint8_t ch = Door_Change_Ch();                // 层号：0=1层 1=2层 2=3层

	if(ch >= MAX_PID_CHANNEL) return;

	Report_Value[MAX_PID_CHANNEL + ch]   = Door_Change_Val();   // 0=门没关 1=门已关到位
	Report_Pending[MAX_PID_CHANNEL + ch] = 1;
}

void Report_Ack(void)
{
	// 简化版：收到 ACK 帧即认为本次上报已被处理
	if(Report_Task.type != 0)
	{
		Report_Task.acked = 1;
		Report_Task.type  = 0;        // 已确认，结束任务
	}
}

void Report_Process(void)
{
	uint32_t now = uwTick;

	// 新增逻辑：当前没有发送任务时，从待发表里取下一路（轮流取，各路公平）
	if(Report_Task.type == 0)
	{
		uint8_t k, slot, d[2];
		for(k = 0; k < REPORT_SLOT_NUM; k++)
		{
			slot = (uint8_t)((Report_Scan + k) % REPORT_SLOT_NUM);
			if(Report_Pending[slot])
			{
				Report_Pending[slot] = 0;
				Report_Scan = (uint8_t)((slot + 1) % REPORT_SLOT_NUM);
				d[0] = slot % MAX_PID_CHANNEL;          // 层号
				d[1] = Report_Value[slot];              // 最新值
				Report_Load((slot < MAX_PID_CHANNEL) ? CMD_UP_BTN_STATE : CMD_UP_DOOR_STATE, d, 2);
				break;
			}
		}
	}

	if(Report_Task.type == 0)      return;   // 没有待发
	if(Report_Task.acked)          return;

	// 总线忙：刚收到上位机数据，别抢
	if((now - PC_Last_Rx_Tick) < UP_BUS_IDLE_MIN)   return;

	// 间隔控制
	if(Report_Task.last_tx != 0 && ((now - Report_Task.last_tx) < UP_REPORT_GAP))
	{
		return;
	}

	// 次数用尽
	if(Report_Task.retry >= UP_REPORT_MAX)
	{
		Report_Task.type = 0;         // 三次没应答，不再管
		return;
	}

	Report_Send(Report_Task.type, Report_Task.data, Report_Task.len);
	Report_Task.retry++;
	Report_Task.last_tx = now;
	if(Report_Task.retry >= UP_REPORT_MAX)
	{
		Report_Task.type = 0;         // 发送次数完成，立即腾出槽位给下一路待发事件
	}
}

//向上位机透传数据
void PC485_Send(uint8_t* Data,uint8_t Len)
{
	RE2 = 1;
	HAL_Delay(10);
	HAL_UART_Transmit(&huart3, Data, Len, 100);
	while(__HAL_UART_GET_FLAG(&huart3, UART_FLAG_TC) == RESET);
	RE2 = 0;
	
}



/**
 * @brief  主板通过 RS485 向指定的测温板发送读取温度请求
 * @param  target_addr: 目标测温板的地址 (0x00 ~ 0x0F)
 */
void RS485_Send_Calib_Request(uint8_t target_addr, uint8_t ch, uint16_t target_temp)
{
    uint8_t tx[8];
    tx[0] = 0xAA; tx[1] = 0x08; tx[2] = target_addr; tx[3] = 0x05;
    tx[4] = ch;
    tx[5] = (uint8_t)(target_temp & 0xFF);
    tx[6] = (uint8_t)(target_temp >> 8);
    uint8_t sum = 0;
    for (int i = 0; i < 7; i++) sum += tx[i];
    tx[7] = sum;
    RE1 = 1;
    HAL_UART_Transmit(&huart1, tx, 8, 100);
    while(__HAL_UART_GET_FLAG(&huart1, UART_FLAG_TC) == RESET);
    RE1 = 0;
}

void RS485_Send_Calib_Query(uint8_t target_addr)
{
    uint8_t tx[6];
    tx[0] = 0xAA; tx[1] = 0x05; tx[2] = target_addr; tx[3] = 0x06;
    uint8_t sum = 0;
    for (int i = 0; i < 4; i++) sum += tx[i];
    tx[4] = sum;
    RE1 = 1;
    HAL_UART_Transmit(&huart1, tx, 5, 100);
    while(__HAL_UART_GET_FLAG(&huart1, UART_FLAG_TC) == RESET);
    RE1 = 0;
}

void RS485_Send_Clear_Calib(uint8_t target_addr)
{
    uint8_t tx[5];
    tx[0] = 0xAA; tx[1] = 0x05; tx[2] = target_addr; tx[3] = 0x07;
    uint8_t sum = 0;
    for (int i = 0; i < 4; i++) sum += tx[i];
    tx[4] = sum;
    RE1 = 1;
    HAL_UART_Transmit(&huart1, tx, 5, 100);
    while(__HAL_UART_GET_FLAG(&huart1, UART_FLAG_TC) == RESET);
    RE1 = 0;
}

void RS485_Send_Save_Calib(uint8_t target_addr)
{
    uint8_t tx[5];
    tx[0] = 0xAA; tx[1] = 0x05; tx[2] = target_addr; tx[3] = 0x08;
    uint8_t sum = 0;
    for (int i = 0; i < 4; i++) sum += tx[i];
    tx[4] = sum;
    RE1 = 1;
    HAL_UART_Transmit(&huart1, tx, 5, 100);
    while(__HAL_UART_GET_FLAG(&huart1, UART_FLAG_TC) == RESET);
    RE1 = 0;
}

void Parse_TempBoard_Calib(uint8_t *rx_buf)
{
    uint8_t addr = rx_buf[2];
    if (addr >= 16) return;
    for (int i = 0; i < 8; i++)
    {
        uint8_t lo = rx_buf[4 + i*2];
        uint8_t hi = rx_buf[4 + i*2 + 1];
        TempBoard_Calib[addr][i] = (int16_t)((hi << 8) | lo);
    }
}
void RS485_Send_Read_Request(uint8_t target_addr)
{
    uint8_t tx_buf[5]; // 请求包很短，总共 5 个字节
    uint8_t sum = 0;
    
    // 1. 组装请求包
    tx_buf[0] = 0xAA;          // 帧头
    tx_buf[1] = 0x05;          // 总长度 (头1 + 长1 + 址1 + 指1 + 校验1 = 5)
    tx_buf[2] = target_addr|0x10;   // 目标地址 (点名测温板)
    tx_buf[3] = 0x01;          // 指令码 (主板向测温板请求温度数据包的指令)
    
    // 2. 计算校验和
    for(int i = 0; i < 4; i++)
    {
        sum += tx_buf[i];
    }
    tx_buf[4] = sum;           // 放入校验和
    
    // 3. 硬件发送 (使用和测温板相连的 UART1 和 RE1)
    RE1 = 1; // 拉高 RE1，控制串口 1 的 485 芯片进入发送模式
    
    HAL_UART_Transmit(&huart1, tx_buf, 5, 100); 
    
	    while(__HAL_UART_GET_FLAG(&huart1, UART_FLAG_TC) == RESET);
    
    RE1 = 0; // 迅速切回接收模式，准备听测温板的回复
}

/***********************************************************************************************
 * 名    称: TIM2_Global_Interrupt()
 * 功    能: 串口超时
 * 入口参数: 无	
 * 出口参数: 无
***********************************************************************************************/

void TIM2_Global_Interrupt()
{
	__HAL_TIM_CLEAR_IT(&htim2, TIM_IT_UPDATE);
	if(SYS_UART_TimeOut > 0) SYS_UART_TimeOut--;
	if(TEMP_RX_TimeOut > 0) TEMP_RX_TimeOut--;
}

/***********************************************************************************************
 * 名    称: TIM8_UpDate_Interrupt()  5S
 * 功    能: PID处理（强制解锁双灯亮，解除解锁先灭再按PID亮灯；PID状态同步更新按键枚举状态）
 * 入口参数: 无	
 * 出口参数: 无
 * 逻辑规则：
 * 1. 强制解锁 → 启动/停止灯均亮，不更新枚举状态；
 * 2. 解除解锁 → 先灭双灯，立即按PID状态亮灯（无延迟）；
 * 3. PID使能 → 启动灯亮、停止灯灭 + 枚举状态设为AREA_RUN；
 * 4. PID失能 → 启动灯灭、停止灯亮 + 枚举状态设为AREA_STOP；
 ***********************************************************************************************/
void TIM8_UpDate_Interrupt(void)
{
	    // 清除中断标志
    __HAL_TIM_CLEAR_IT(&htim8, TIM_IT_UPDATE);
    float tem_data = 0.0f, tem_value = 0.0f;
    int8_t pid_output = 0;
    uint8_t ch = 0;



    // 临界区保护：防止状态被主循环篡改
    __disable_irq();

    // 遍历三通道执行PID逻辑
    for (ch = 0; ch < MAX_PID_CHANNEL; ch++)
    {
        pid_output = 0;
        
        // 核心修改1：读取当前枚举状态 + PID状态
//        Area_State_E cur_area_state = Area_State_Array[ch];
//        bool is_force_unlock = (cur_area_state == AREA_FORCE_UNLOCK);
        bool pid_en = PID_EN[ch];

        // PID核心控制逻辑
        if (pid_en)
        {
						if(PID_Early[ch] > 0)	PID_Early[ch]--;				//PID刚启动计数
            // 吸合安全门（强制解锁时除外）
//            if(!is_force_unlock)
//            {
//                Set_SafeOut(ChannelConfig[ch].SafeOut, true);
//            }
//            else
//            {
//                Set_SafeOut(ChannelConfig[ch].SafeOut, false);
//            }
						Set_SafeOut(ChannelConfig[ch].SafeOut, true);		//柜门上锁
//            ChannelConfig[ch].Superheat = true;							

            // 读取并转换温度（校验PT100通道合法性）
            if (PidCh[ch].PT100_Chan < PT100_MAX_CHANNEL)
            {
                tem_value = TempValue_Avg[PidCh[ch].PT100_Chan];
                tem_data = tem_value / 100.0f; // 转换为℃
            }
            else
            {
                tem_data = 0.0f; // 非法通道，强制低温
            }

            // 低温/探头断线保护（<10℃ 立即停加热；连续 5 次 * 2s = 10s 自动停该层 PID 回 0-空闲）
            {
                static uint8_t low_temp_cnt[MAX_PID_CHANNEL] = {0};
                if (tem_data < PID_LOW_TEMP_LIMIT)
                {
                    pid_output = 0;            // 超低低温/探头断线时立即停加热
                    PidCh[ch].SumError = 0.0f; // 清零积分
                    if (low_temp_cnt[ch] < 5) low_temp_cnt[ch]++;
                    if (low_temp_cnt[ch] >= 5)
                    {
                        PID_EN[ch] = false;          // 连续 10s 异常低温 -> 自动停机，不伪装 1-老化中
                        SYS_Status = SYS_TEMP_ERR;   // 0x0D 测温异常/探头断线
                        low_temp_cnt[ch] = 0;
                    }
                }
                else
                {
                    low_temp_cnt[ch] = 0;
                    // 执行PID计算
                    pid_output = pid_pro(&PidCh[ch], tem_data);
                }
            }

            // 排风控制逻辑
            if (pid_output <= 0)
            {
                pid_output = 0;

            }
//            else if (PidCh[ch].NowError >= 0)
//            {
                // ChannelConfig[ch].Superheat = false;
//            }
						// 新增逻辑：加热阶段不开风阀（1-老化中）
						Update_Area_Cool_And_State(ch, false);

            ChannelConfig[ch].FS_OFF = true;
        }
        else
        {
						bool just_stopped = ChannelConfig[ch].FS_OFF;
						PID_Early[ch] = 5;
            pid_output = 0;

            // 同步更新 Superheat 与三状态（2-降温中 / 0-空闲）
            Update_Area_Cool_And_State(ch, just_stopped);

            if (ChannelConfig[ch].FS_OFF)
            {
                if(Cool_Done(ch) || !Layer_Powered(ch) || Power_Fault_Stop[ch] || E_Stop_Active() || E_Stop_Latched())
                {
                    Set_SafeOut(ChannelConfig[ch].SafeOut, false);
                }
                ChannelConfig[ch].FS_OFF = false;
                PidCh[ch].SumError = 0.0f;
            }
        }
        // ========== 按你的要求实现的PWM计算逻辑 ==========
        uint32_t pwm_val = 0;
        // 步骤1：PID输出限幅（0~PID_MAX=100）
        int8_t safe_pid_output = pid_output;
        if (safe_pid_output < 0) safe_pid_output = 0;
        if (safe_pid_output > PID_MAX) safe_pid_output = PID_MAX;

        // 步骤2：初始PWM计数值 = 限幅后PID输出 × Time_Cnt
        pwm_val = (uint32_t)safe_pid_output * Time_Cnt;

        // 步骤3：PWM_MAX_SCALE兜底（确保是0~100的百分比值）
        uint32_t safe_pwm_scale = PWM_MAX_SCALE[ch];
        if (safe_pwm_scale > PWM_MAX_SCALE_HARD_LIMIT)
        {
            safe_pwm_scale = PWM_MAX_SCALE_HARD_LIMIT;
            PWM_MAX_SCALE[ch] = safe_pwm_scale;
        }

        // 步骤4：限幅校验 = PWM_MAX_SCALE × Time_Cnt
        uint32_t pwm_limit = safe_pwm_scale * Time_Cnt;
        if (pwm_val > pwm_limit)
        {
            pwm_val = pwm_limit;
        }

        // 步骤5：单温区 1 路 PID 同步驱动双路加温（Y26=TIM8_CH2 左发热管T6，Y27=TIM8_CH1 右发热管T7）
        //        任一发热管温度 >= 150℃ 时仅切断对应加热管，腔体超温/急停时双路全切
        if(Heat_Stop[ch])
        {
            pwm_val = 0;
            PidCh[ch].SumError = 0.0f;    // 清积分，避免恢复后功率突跳
        }

        __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_2, Heater1_OT ? 0U : pwm_val);  // Y26 加温1（左发热管）
        __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_1, Heater2_OT ? 0U : pwm_val);  // Y27 加温2（右发热管）

        // 调试打印（可选）
        #if APP_Debug
        printf("CH%d: PID输出=%d, 初始PWM值=%lu, 限幅值=%lu, 最终CCR=%lu, 占空比=%.1f%%\r\n",
               ch, safe_pid_output, (uint32_t)safe_pid_output*Time_Cnt,
               pwm_limit, pwm_val, (float)pwm_val/Time_Cnt*100);
        #endif
        // ========== PWM计算逻辑结束 ==========
    }
		
		LEDR = !LEDR;
		
    // 心跳包超时处理
    if (Heartbeat_Pack > 0)
    {
        Heartbeat_Pack--;		//调试屏蔽
    }
    else if (Heartbeat_Pack == 0)
    {
        bool any_was_en = false;
        // 心跳包超时：正在运行老化的通道强制停止加热；空闲未启动时不误置心跳故障
        for (ch = 0; ch < MAX_PID_CHANNEL; ch++)
        {
            bool was_en = PID_EN[ch];
            if (was_en) any_was_en = true;
            PID_EN[ch] = false;
            __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_1, 0);
            __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_2, 0);
            PidCh[ch].SumError = 0.0f;
            Update_Area_Cool_And_State(ch, was_en);
            if(Cool_Done(ch) || !Layer_Powered(ch))
            {
                Set_SafeOut(ChannelConfig[ch].SafeOut, false);
            }
        }
        if (any_was_en && (SYS_Status == SYS_OK)) SYS_Status = SYS_PACK_ERR;
    }

    // 开启中断
    __enable_irq();

    #if APP_Debug
    LEDR = !LEDR;
    #endif
}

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
		DIS_EAB();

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
     EN_EAB();
}

/***********************************************************************************************
 * 名    称: Get_All_Temp_To_Array()
 * 功    能: 获取所有通道温度
 * 入口参数: 无
 * 出口参数: 无
***********************************************************************************************/
static uint8_t scan_state = 0;  
static uint8_t  Channel_x_To_Read = 0;
uint16_t Temp_Array[8] = {0};								//温度数组
uint8_t Fault_Status[8]={0};								//错误数组
int16_t CalibOffset[8] = {-80,-30,31,99,-80,-30,31,99};//温度校准数组

void Get_All_Temp_To_Array(void)
{
    static uint32_t timer_tick = 0;     
    
    switch(scan_state)
    {
        case 0:  // 切换通道
            PT100_Select_Channel(Channel_x_To_Read);
            timer_tick = uwTick;         
            scan_state = 1;                 
            break;
            
        case 1: // 开始转换
            if((uwTick - timer_tick) >= 250) 
            {
                RTD_Driver_WriteReg(0x00, 0xB3); // 启动转换
                timer_tick = uwTick;             
                scan_state = 2;                  
            }
            break;
            
        case 2: // 读取数据
            if((uwTick - timer_tick) >= 150)
            {
                // 读取原始温度
                uint16_t raw = RTD_Driver_Read_Temp();
                int32_t cal = raw;
                if (raw > 0) cal += CalibOffset[Channel_x_To_Read]; //加校准数组
                if (cal < 0) cal = 0; //如果负温度置零
                if (cal > 65535) cal = 65535; 
                Temp_Array[Channel_x_To_Read] = (uint16_t)cal;                
								Fault_Status[0] = RTD_Driver_ReadReg(0x00);
								Fault_Status[1] = RTD_Driver_ReadReg(0x01);
								Fault_Status[2] = RTD_Driver_ReadReg(0x02);
								Fault_Status[3] = RTD_Driver_ReadReg(0x03);
								Fault_Status[4] = RTD_Driver_ReadReg(0x04);
								Fault_Status[5] = RTD_Driver_ReadReg(0x05);
								Fault_Status[6] = RTD_Driver_ReadReg(0x06);
								Fault_Status[7] = RTD_Driver_ReadReg(0x07);
							
                Channel_x_To_Read++;
                if(Channel_x_To_Read >= 4) 
                {
										Channel_x_To_Read = 0; 
                }
								
                scan_state = 0; 
            }
            break;
    }
}

/***********************************************************************************************
 * 名    称: IAP_Write_Appbin()
 * 功    能: Flash内容写入
 * 入口参数: uint32_t WriteAddr
 * 					uint8_t *pBuffer
 * 					uint32_t NumToWrite
 * 出口参数: 无
***********************************************************************************************/

uint8_t IAP_Write_Appbin(uint32_t WriteAddr,uint8_t *pBuffer,uint32_t NumToWrite)
{
	uint32_t i = 0;
	uint16_t Data;
	uint8_t Status = 1;
	if (WriteAddr < STM32_FLASH_BASE || (WriteAddr >= (STM32_FLASH_BASE + 1024 * STM32_FLASH_SIZE)))	return Status;				
	if(WriteAddr % STM_SECTOR_SIZE)	return Status;
	/*开始写入*/
	HAL_FLASH_Unlock();	//解锁
	FLASH_PageErase(WriteAddr);
	FLASH_WaitForLastOperation(100);            	//等待上次操作完成
	CLEAR_BIT(FLASH->CR, FLASH_CR_PER);//不加无法写入
	
	for(i = 0; i < NumToWrite; i += 2)
	{
		Data  = (uint16_t)pBuffer[i + 1] << 8;
		Data |= (uint16_t)pBuffer[i];
		if(HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD,WriteAddr,Data) != HAL_OK) return Status;
		WriteAddr += 2;
	}
	Status = 0;
	HAL_FLASH_Lock(); //上锁
	return Status;
}

