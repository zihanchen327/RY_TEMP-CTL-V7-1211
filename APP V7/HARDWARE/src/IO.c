#include "IO.h"

/* ===================== 睿音老化柜 V7.0 IO 分配与控制逻辑 =====================
 * 输入（光耦闭合=1，断开=0）：
 *   X00 急停（常闭：断开=0触发急停）
 *   X01 风阀门开限（常开：1=到位）       X02 风阀门关限（常开：1=到位）
 *   X05 循环风机过载（KM4，常开：1=过载）
 *   X06 推杆开到位限位（常开：1=到位）   X07 推杆关到位限位（常开：1=到位）
 *   X10 超温排风扇过载（KM2，常开：1=过载）
 *   X11 负载区超温排风扇过载（KM3，常开：1=过载）
 *   X12 总电接通（KM1，常开：1=已接通）
 *
 * 输出：
 *   Y01(KA2) 风阀启动（出风口开）        Y02(KA3) 风阀关闭（出风口关）
 *   Y03(KA4) 底部推杆关闭（进风口关）    Y10(KA9) 底部推杆打开（进风口开）
 *   Y04(KA5) 安全门磁吸1（上位机控制）   Y05(KA6) 安全门磁吸2（上位机控制）
 *   Y06(KA7) 超温排风扇启动              Y07(KA8) 负载区排风扇启动
 *   Y11(K10) 循环风机启动
 *   Y14/Y15/Y16/Y17 绿/黄/红灯/报警发生器（上位机控制，固件不自动改写）
 *   Y26(TIM8_CH2) 加温1（左发热管 T6）   Y27(TIM8_CH1) 加温2（右发热管 T7）
 * ========================================================================= */

static bool manual_op_lock[MAX_PID_CHANNEL] = {false};

// 加热保护标志：1=强制停止全部加热（急停/腔体超温），由 TIM8 中断读取
bool Heat_Stop[MAX_PID_CHANNEL] = {false};
// 发热管独立超温切断标志（T6 >= 150℃ 切 Y26；T7 >= 150℃ 切 Y27）
bool Heater1_OT = false;
bool Heater2_OT = false;
// 运行中掉电故障锁存标志（1=全关停机+解门锁，直到下次重新启动PID清除）
bool Power_Fault_Stop[MAX_PID_CHANNEL] = {false};

// 急停 50ms 消抖 + 独立锁存（常闭触点断开触发）
#define ESTOP_DEBOUNCE_CNT  5U
static bool    e_stop_state   = false;  // 消抖后的急停实时状态（true=当前触发急停）
static uint8_t e_stop_cnt     = 0;      // 10ms 消抖采样计数
static bool    e_stop_latched = false;  // 急停全局锁存标志

// ===================== 双继电器风阀 / 推杆状态机 =====================
typedef enum
{
	MV_IDLE     = 0,
	MV_OPENING  = 1,
	MV_CLOSING  = 2,
	MV_DEADTIME = 3
} MotorValve_State_E;

typedef struct
{
	MotorValve_State_E state;
	uint8_t            last_target;    // 上一次目标（0=关 1=开 0xFF=未初始化）
	uint8_t            open_timeout;   // 开到位超时锁定（防止30s后反复驱动）
	uint8_t            close_timeout;  // 关到位超时锁定
	uint32_t           move_start;     // 开始驱动时间戳（ms）
	uint32_t           dead_start;     // 换向死区时间戳（ms）
} MotorValve_t;

static MotorValve_t s_damper   = {MV_IDLE, 0xFF, 0, 0, 0, 0}; // 上出风口风阀（Y01/Y02 + X01/X02）
static MotorValve_t s_actuator = {MV_IDLE, 0xFF, 0, 0, 0, 0}; // 下进风口底部推杆（Y10/Y03 + X06/X07）

static void MotorValve_StopAll(void);
static void MotorValve_Update(MotorValve_t *mv, bool want_open, bool open_lim, bool close_lim,
                              uint8_t *open_out, uint8_t *close_out);
static void Heat_Protect_Process(uint8_t ch);

/***********************************************************************************************
 * 名    称: Set_One_IO_OUT()
 * 功    能: 设置单个输出状态（上位机 0x02 指令）
 ***********************************************************************************************/
void Set_One_IO_OUT(uint8_t Chanle, uint8_t EN)
{
	uint8_t val = (EN != 0) ? 1 : 0;
	switch(Chanle)
	{
		case 0:		Y00 = val;	break;
		case 1:		Y01 = val;	break;			//风阀启动
		case 2:		Y02 = val;	break;			//风阀关闭
		case 3:		Y03 = val;	break;			//底部推杆关闭
		case 4:		Y04 = val;	break;			//安全门磁吸1
		case 5:		Y05 = val;	break;			//安全门磁吸2
		case 6:		Y06 = val;	break;			//超温排风扇启动
		case 7:		Y07 = val;	break;			//负载区排风扇启动
		case 8:		Y10 = val;	break;			//底部推杆打开
		case 9:		Y11 = val;	break;			//循环风机启动
		case 10:	Y12 = val;	break;
		case 11:	Y13 = val;	break;
		case 12:	Y14 = val;	break;			//绿灯（上位机控制）
		case 13:	Y15 = val;	break;			//黄灯（上位机控制）
		case 14:	Y16 = val;	break;			//红灯（上位机控制）
		case 15:	Y17 = val;	break;			//报警发生器（上位机控制）
		case 16:	Y20 = val;	break;
		case 17:	Y21 = val;	break;
		case 18:	Y22 = val;	break;
		case 19:	Y23 = val;	break;
		case 24:	Y30 = val;	break;
		case 25:	Y31 = val;	break;
		case 26:	Y32 = val;	break;
		case 27:	Y33 = val;	break;
		case 28:	Y34 = val;	break;
		case 29:	Y35 = val;	break;
		case 30:	Y36 = val;	break;
		case 31:	Y37 = val;	break;
		default:	break;
	}
}

/***********************************************************************************************
 * 名    称: Set_All_IO_OUT()
 * 功    能: 设置所有输出状态（上位机 0x01 指令）
 ***********************************************************************************************/
void Set_All_IO_OUT(uint8_t* EN)
{
	uint8_t OUT_EN;
	OUT_EN = *EN;
	Y00 = ((OUT_EN & 0x01) != 0);
	Y01 = ((OUT_EN & 0x02) != 0);
	Y02 = ((OUT_EN & 0x04) != 0);
	Y03 = ((OUT_EN & 0x08) != 0);
	Y04 = ((OUT_EN & 0x10) != 0);
	Y05 = ((OUT_EN & 0x20) != 0);
	Y06 = ((OUT_EN & 0x40) != 0);
	Y07 = ((OUT_EN & 0x80) != 0);
	OUT_EN = *(EN + 1);
	Y10 = ((OUT_EN & 0x01) != 0);
	Y11 = ((OUT_EN & 0x02) != 0);
	Y12 = ((OUT_EN & 0x04) != 0);
	Y13 = ((OUT_EN & 0x08) != 0);
	Y14 = ((OUT_EN & 0x10) != 0);
	Y15 = ((OUT_EN & 0x20) != 0);
	Y16 = ((OUT_EN & 0x40) != 0);
	Y17 = ((OUT_EN & 0x80) != 0);
	OUT_EN = *(EN + 2);
	Y20 = ((OUT_EN & 0x01) != 0);
	Y21 = ((OUT_EN & 0x02) != 0);
	Y22 = ((OUT_EN & 0x04) != 0);
	Y23 = ((OUT_EN & 0x08) != 0);
	OUT_EN = *(EN + 3);
	Y30 = ((OUT_EN & 0x01) != 0);
	Y31 = ((OUT_EN & 0x02) != 0);
	Y32 = ((OUT_EN & 0x04) != 0);
	Y33 = ((OUT_EN & 0x08) != 0);
	Y34 = ((OUT_EN & 0x10) != 0);
	Y35 = ((OUT_EN & 0x20) != 0);
	Y36 = ((OUT_EN & 0x40) != 0);
	Y37 = ((OUT_EN & 0x80) != 0);
}

/***********************************************************************************************
 * 名    称: Get_Out_IO()
 * 功    能: 获取输出状态（上位机 0x03 指令）
 ***********************************************************************************************/
void Get_Out_IO(uint8_t* Data)
{
	uint8_t Status = 0;
	Status  = Read_Y37 << 7;
	Status += Read_Y36 << 6;
	Status += Read_Y35 << 5;
	Status += Read_Y34 << 4;
	Status += Read_Y33 << 3;
	Status += Read_Y32 << 2;
	Status += Read_Y31 << 1;
	Status += Read_Y30;
	*Data++ = Status;

	Status  = Read_Y23 << 3;
	Status += Read_Y22 << 2;
	Status += Read_Y21 << 1;
	Status += Read_Y20;
	*Data++ = Status;

	Status  = Read_Y17 << 7;
	Status += Read_Y16 << 6;
	Status += Read_Y15 << 5;
	Status += Read_Y14 << 4;
	Status += Read_Y13 << 3;
	Status += Read_Y12 << 2;
	Status += Read_Y11 << 1;
	Status += Read_Y10;
	*Data++ = Status;

	Status  = Read_Y07 << 7;
	Status += Read_Y06 << 6;
	Status += Read_Y05 << 5;
	Status += Read_Y04 << 4;
	Status += Read_Y03 << 3;
	Status += Read_Y02 << 2;
	Status += Read_Y01 << 1;
	Status += Read_Y00;
	*Data = Status;
}

/***********************************************************************************************
 * 名    称: Get_In_IO()
 * 功    能: 获取输入状态（上位机 0x04 指令）
 ***********************************************************************************************/
void Get_In_IO(uint8_t* Data)
{
	uint8_t Status = 0;

	/* Data[0]：X27..X20 */
	Status  = X27 << 7;
	Status += X26 << 6;
	Status += X25 << 5;
	Status += X24 << 4;
	Status += X23 << 3;
	Status += X22 << 2;
	Status += X21 << 1;
	Status += X20;
	*Data++ = Status;

	/* Data[1]：X17..X10 */
	Status  = X17 << 7;
	Status += X16 << 6;
	Status += X15 << 5;
	Status += X14 << 4;
	Status += X13 << 3;
	Status += X12 << 2;		//X12 总电接通
	Status += X11 << 1;		//X11 负载区超温排风扇过载
	Status += X10;			//X10 超温排风扇过载
	*Data++ = Status;

	/* Data[2]：X07..X00 */
	Status  = X07 << 7;		//X07 推杆关到位限位
	Status += X06 << 6;		//X06 推杆开到位限位
	Status += X05 << 5;		//X05 循环风机过载
	Status += X04 << 4;
	Status += X03 << 3;
	Status += X02 << 2;		//X02 风阀门关限
	Status += X01 << 1;		//X01 风阀门开限
	Status += X00;			//X00 急停（常闭：1=闭合正常，0=断开触发）
	*Data = Status;
}

/* ===================== 双继电器风阀 / 推杆状态机实现 ===================== */
static void MotorValve_StopAll(void)
{
	DAMPER_OPEN_OUT    = 0;
	DAMPER_CLOSE_OUT   = 0;
	ACTUATOR_OPEN_OUT  = 0;
	ACTUATOR_CLOSE_OUT = 0;

	s_damper.state         = MV_IDLE;
	s_damper.last_target   = 0xFF;
	s_damper.open_timeout  = 0;
	s_damper.close_timeout = 0;

	s_actuator.state         = MV_IDLE;
	s_actuator.last_target   = 0xFF;
	s_actuator.open_timeout  = 0;
	s_actuator.close_timeout = 0;
}

static void MotorValve_Update(MotorValve_t *mv, bool want_open, bool open_lim, bool close_lim,
                              uint8_t *open_out, uint8_t *close_out)
{
	uint8_t target = want_open ? 1U : 0U;
	uint32_t now = uwTick;

	// 目标方向变化时清除超时锁定，允许新方向重新动作
	if(mv->last_target != target)
	{
		mv->last_target   = target;
		mv->open_timeout  = 0;
		mv->close_timeout = 0;
	}

	switch(mv->state)
	{
		case MV_IDLE:
			*open_out  = 0;
			*close_out = 0;
			if(want_open)
			{
				if(!open_lim && !mv->open_timeout)
				{
					mv->move_start = now;
					mv->state      = MV_OPENING;
					*open_out      = 1;
				}
			}
			else
			{
				if(!close_lim && !mv->close_timeout)
				{
					mv->move_start = now;
					mv->state      = MV_CLOSING;
					*close_out     = 1;
				}
			}
			break;

		case MV_OPENING:
			if(!want_open)
			{
				// 需要反转关闭：先双断并进入 500ms 换向死区
				*open_out      = 0;
				*close_out     = 0;
				mv->dead_start = now;
				mv->state      = MV_DEADTIME;
			}
			else if(open_lim)
			{
				// 开限到位：停止驱动
				*open_out  = 0;
				*close_out = 0;
				mv->state  = MV_IDLE;
			}
			else if((now - mv->move_start) >= VALVE_TIMEOUT_MS)
			{
				// 30s 到位超时保护：停止驱动防烧电机
				*open_out        = 0;
				*close_out       = 0;
				mv->open_timeout = 1;
				mv->state        = MV_IDLE;
			}
			else
			{
				*open_out  = 1;
				*close_out = 0;
			}
			break;

		case MV_CLOSING:
			if(want_open)
			{
				// 需要反转打开：先双断并进入 500ms 换向死区
				*open_out      = 0;
				*close_out     = 0;
				mv->dead_start = now;
				mv->state      = MV_DEADTIME;
			}
			else if(close_lim)
			{
				// 关限到位：停止驱动
				*open_out  = 0;
				*close_out = 0;
				mv->state  = MV_IDLE;
			}
			else if((now - mv->move_start) >= VALVE_TIMEOUT_MS)
			{
				// 30s 到位超时保护：停止驱动防烧电机
				*open_out         = 0;
				*close_out        = 0;
				mv->close_timeout = 1;
				mv->state         = MV_IDLE;
			}
			else
			{
				*open_out  = 0;
				*close_out = 1;
			}
			break;

		case MV_DEADTIME:
			*open_out  = 0;
			*close_out = 0;
			if((now - mv->dead_start) >= VALVE_DEADTIME_MS)
			{
				mv->state = MV_IDLE;
			}
			break;

		default:
			*open_out  = 0;
			*close_out = 0;
			mv->state  = MV_IDLE;
			break;
	}
}

/* ===================== 立即切断双路加热 PWM ===================== */
static void Heater_PWM_ZeroAll(void)
{
	__HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_1, 0);   // Y27 加温2
	__HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_2, 0);   // Y26 加温1
}

/***********************************************************************************************
 * 名    称: Signal_Dispose()
 * 功    能: 信号与故障保护处理（70ms周期）
 ***********************************************************************************************/
void Signal_Dispose(void)
{
	static bool pid_last_status[MAX_PID_CHANNEL] = {false};
	uint8_t ch = 0;

	// ---------- 0. 急停（X00 常闭断开触发）：全停 + 解门锁，锁存到上位机重新使能 ----------
	if(E_Stop_Active()) e_stop_latched = true;
	if(e_stop_latched)
	{
		if(PID_EN[0])
		{
			__disable_irq();
			PID_EN[0]          = false;
			Heater_PWM_ZeroAll();
			PidCh[0].SumError  = 0.0f;
			__enable_irq();
			Clear_Manual_Op_Lock(0);
		}
		ChannelConfig[0].Superheat = false;
		Area_State_Array[0]        = AREA_WAIT;
		MotorValve_StopAll();                    // 停止风阀/推杆驱动
		CIRC_FAN_OUT         = 0;                // 关循环风机 Y11
		OT_EXHAUST_FAN_OUT   = 0;                // 关超温排风扇 Y06
		LOAD_EXHAUST_FAN_OUT = 0;                // 关负载区排风扇 Y07
	}

	// -------------------------- 1. PID 使能状态变化检测 --------------------------
	for(ch = 0; ch < MAX_PID_CHANNEL; ch++)
	{
		if(PID_EN[ch] != pid_last_status[ch])
		{
			__disable_irq();
			pid_last_status[ch] = PID_EN[ch];
			__enable_irq();

			if(PID_EN[ch] == true)
			{
				Power_Fault_Stop[ch] = false;
				SYS_Status           = SYS_OK;
				CIRC_FAN_OUT         = 1;        // 老化开始即启动循环风机 Y11
			}
			else
			{
				if(Cool_Done(ch) || !Layer_Powered(ch))
				{
					CIRC_FAN_OUT = 0;
				}
			}
		}
	}

	// -------------------------- 2. 腔体超温(110℃) + 左右发热管超温(150℃) 保护 --------------------------
	Heat_Protect_Process(0);

	// -------------------------- 3. 循环风机过载（X05）→ 停加热、关循环风机、报 0x01 --------------------------
	{
		static uint8_t circ_ol_cnt = 0;
		if(CIRC_FAN_OL)
		{
			if(circ_ol_cnt < 2) circ_ol_cnt++;
			if(circ_ol_cnt >= 2)
			{
				bool was_en;
				__disable_irq();
				was_en            = PID_EN[0];
				PID_EN[0]         = false;
				Heater_PWM_ZeroAll();
				PidCh[0].SumError = 0.0f;
				__enable_irq();
				Update_Area_Cool_And_State(0, was_en);
				CIRC_FAN_OUT = 0;
				SYS_Status   = SYS_FAN1_ERR;
			}
		}
		else
		{
			circ_ol_cnt = 0;
		}
	}

	// -------------------------- 3b. 超温排风扇过载（X10）→ 关Y06、停加热、报 0x02 --------------------------
	{
		static uint8_t ot_ol_cnt = 0;
		if(OT_FAN_OL)
		{
			if(ot_ol_cnt < 2) ot_ol_cnt++;
			if(ot_ol_cnt >= 2)
			{
				__disable_irq();
				PID_EN[0]         = false;
				Heater_PWM_ZeroAll();
				PidCh[0].SumError = 0.0f;
				__enable_irq();
				OT_EXHAUST_FAN_OUT = 0;
				SYS_Status         = SYS_OT_FAN_ERR;
			}
		}
		else
		{
			ot_ol_cnt = 0;
		}
	}

	// -------------------------- 3c. 负载区排风扇过载（X11）→ 关Y07、停加热、报 0x09 --------------------------
	{
		static uint8_t load_ol_cnt = 0;
		if(LOAD_FAN_OL)
		{
			if(load_ol_cnt < 2) load_ol_cnt++;
			if(load_ol_cnt >= 2)
			{
				bool was_en;
				__disable_irq();
				was_en            = PID_EN[0];
				PID_EN[0]         = false;
				Heater_PWM_ZeroAll();
				PidCh[0].SumError = 0.0f;
				__enable_irq();
				Update_Area_Cool_And_State(0, was_en);
				LOAD_EXHAUST_FAN_OUT = 0;
				SYS_Status           = SYS_LOAD_FAN_ERR;
			}
		}
		else
		{
			load_ol_cnt = 0;
		}
	}

	// -------------------------- 4. 运行中总电断开（X12==0）→ 全关停机 + 解门锁 --------------------------
	{
		static uint8_t pwr_loss_cnt = 0;
		if(PID_EN[0] && (PID_Early[0] == 0) && !Layer_Powered(0))
		{
			if(pwr_loss_cnt < 3) pwr_loss_cnt++;
			if(pwr_loss_cnt >= 3)
			{
				__disable_irq();
				PID_EN[0]                  = false;
				Power_Fault_Stop[0]        = true;
				ChannelConfig[0].Superheat = false;
				Area_State_Array[0]        = AREA_WAIT;
				Heater_PWM_ZeroAll();
				PidCh[0].SumError          = 0.0f;
				__enable_irq();

				Clear_Manual_Op_Lock(0);
				MotorValve_StopAll();
				CIRC_FAN_OUT         = 0;
				OT_EXHAUST_FAN_OUT   = 0;
				LOAD_EXHAUST_FAN_OUT = 0;
				SYS_Status           = SYS_SMOKE1_ERR;
			}
		}
		else
		{
			pwr_loss_cnt = 0;
		}
	}
}

/* ====================== 腔体超温 + 左右发热管超温保护 ====================== */
static float Heat_Layer_Temp(uint8_t ch)
{
	uint8_t idx = PidCh[ch].PT100_Chan;

	if(idx >= PT100_MAX_CHANNEL) return -1.0f;
	return (float)TempValue_Avg[idx] / 100.0f;
}

static void Heat_Protect_Process(uint8_t ch)
{
	bool stop = false;
	float t_h1 = (float)TempValue_Avg[TEMP_CH_HEATER1] / 100.0f;  // T6 左边发热管（加温1 Y26）
	float t_h2 = (float)TempValue_Avg[TEMP_CH_HEATER2] / 100.0f;  // T7 右边发热管（加温2 Y27）

	// 1. 急停或腔体超温（>= 110℃）：停止双路加热
	if(E_Stop_Active() || E_Stop_Latched())
	{
		stop = true;
	}
	else
	{
		float t = Heat_Layer_Temp(ch);
		if((t >= 0.0f) && (t >= HEAT_OT_LIMIT_C))
		{
			stop = true;
			if(PID_EN[ch])
			{
				__disable_irq();
				PID_EN[ch]        = false;
				Heater_PWM_ZeroAll();
				PidCh[ch].SumError = 0.0f;
				__enable_irq();
				Update_Area_Cool_And_State(ch, true);
			}
		}
	}
	Heat_Stop[ch] = stop;

	// 2. 左边发热管（T6）超温保护：>= 150℃ 立即切断加温1（Y26 / TIM8_CH2），锁存不自动恢复
	if(t_h1 >= HEATER_TUBE_OT_LIMIT_C)
	{
		Heater1_OT = true;
		__HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_2, 0);
		if(SYS_Status == SYS_OK) SYS_Status = SYS_HEAT1_ERR;
	}

	// 3. 右边发热管（T7）超温保护：>= 150℃ 立即切断加温2（Y27 / TIM8_CH1），锁存不自动恢复
	if(t_h2 >= HEATER_TUBE_OT_LIMIT_C)
	{
		Heater2_OT = true;
		__HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_1, 0);
		if(SYS_Status == SYS_OK) SYS_Status = SYS_HEAT2_ERR;
	}
}

/***********************************************************************************************
 * 名    称: Radiating()
 * 功    能: 排风散热、风阀/推杆联动、循环风机与负载区排风控制（70ms周期）
 ***********************************************************************************************/
void Radiating(void)
{
	bool superheat;
	bool circ_on;
	bool ot_fan_on;
	bool power_ok = Layer_Powered(0) && !Power_Fault_Stop[0]
	                && !E_Stop_Active() && !E_Stop_Latched();

	// 1. 刷新降温滞回与三状态
	Update_Area_Cool_And_State(0, false);
	superheat = ChannelConfig[0].Superheat;

	// 2. 风阀（Y01/Y02 + X01/X02）与底部推杆（Y10/Y03 + X06/X07）自动联动
	//    排风降温时打开，加热/空闲时关闭；带 500ms 换向延时 + 30s 到位超时保护
	if(E_Stop_Active() || E_Stop_Latched() || !Layer_Powered(0))
	{
		MotorValve_StopAll();
	}
	else
	{
		uint8_t d_open = 0, d_close = 0;
		uint8_t a_open = 0, a_close = 0;

		MotorValve_Update(&s_damper, superheat, DAMPER_OPEN_LIM, DAMPER_CLOSE_LIM, &d_open, &d_close);
		DAMPER_OPEN_OUT  = d_open;
		DAMPER_CLOSE_OUT = d_close;

		MotorValve_Update(&s_actuator, superheat, ACTUATOR_OPEN_LIM, ACTUATOR_CLOSE_LIM, &a_open, &a_close);
		ACTUATOR_OPEN_OUT  = a_open;
		ACTUATOR_CLOSE_OUT = a_close;
	}

	// 3. 超温排风扇（Y06）：必须等风阀开到位（X01）后才启动；无过载/急停/断电
	ot_fan_on = superheat && DAMPER_OPEN_LIM && !OT_FAN_OL && power_ok;
	OT_EXHAUST_FAN_OUT = ot_fan_on ? 1 : 0;

	// 4. 循环风机（Y11）：老化中或降温中开启（无过载/断电/急停），空闲自动关闭
	circ_on = (PID_EN[0] || superheat) && !CIRC_FAN_OL && power_ok;
	CIRC_FAN_OUT = circ_on ? 1 : 0;

	// 5. 负载区排风扇（Y07）：由 T5（负载区温度）控制，> PF_Temp 开，< PF_Temp-2℃ 关
	if(LOAD_FAN_OL || !Layer_Powered(0) || E_Stop_Active() || E_Stop_Latched())
	{
		LOAD_EXHAUST_FAN_OUT = 0;
	}
	else
	{
		uint16_t pf_hi = (uint16_t)PF_Temp * 100U;
		uint16_t pf_lo = (pf_hi > 200U) ? (pf_hi - 200U) : 0U;
		if(TempValue_Avg[TEMP_CH_LOAD_AREA] > pf_hi)
		{
			LOAD_EXHAUST_FAN_OUT = 1;
		}
		else if(TempValue_Avg[TEMP_CH_LOAD_AREA] < pf_lo)
		{
			LOAD_EXHAUST_FAN_OUT = 0;
		}
	}
}

/* ===================== 急停 10ms 消抖扫描与对外接口 ===================== */
static void E_Stop_Scan_10ms(void)
{
	if(E_STOP_INPUT)
	{
		if(e_stop_cnt < ESTOP_DEBOUNCE_CNT) e_stop_cnt++;
		if(e_stop_cnt >= ESTOP_DEBOUNCE_CNT)
		{
			e_stop_state   = true;
			e_stop_latched = true;
		}
	}
	else
	{
		if(e_stop_cnt > 0) e_stop_cnt--;
		if(e_stop_cnt == 0)
		{
			e_stop_state = false;
		}
	}
}

bool E_Stop_Active(void)  { return e_stop_state; }
bool E_Stop_Latched(void) { return e_stop_latched; }
void E_Stop_Clear_Latch(void)
{
	if(!e_stop_state)
	{
		e_stop_latched = false;
	}
}

void Clear_Manual_Op_Lock(uint8_t ch)
{
	if(ch >= MAX_PID_CHANNEL) return;
	__disable_irq();
	manual_op_lock[ch] = false;
	__enable_irq();
}

void Set_Manual_Op_Lock(uint8_t ch)
{
	if(ch >= MAX_PID_CHANNEL) return;
	__disable_irq();
	manual_op_lock[ch] = true;
	__enable_irq();
}

bool Get_Manual_Op_Lock(uint8_t ch)
{
	bool lock_state = false;
	if(ch < MAX_PID_CHANNEL)
	{
		__disable_irq();
		lock_state = manual_op_lock[ch];
		__enable_irq();
	}
	return lock_state;
}

/* ===================== 总电接通状态（X12：1=已接通，0=断电） ===================== */
bool Layer_Powered(uint8_t ch)
{
	(void)ch;
	return MAIN_POWER_ON;
}

/* ===================== 三状态与 30s 定时降温统一刷新 =====================
 * 0 - 空闲  (AREA_WAIT)：PID_EN=0 且 30s 降温结束（或未启动/断电/急停全关）-> 门锁释放，风机停，风阀推杆关
 * 1 - 老化中(AREA_RUN) ：PID_EN=1 -> 门锁吸合，加热+循环风机开
 * 2 - 降温中(AREA_STOP)：老化刚结束定时排风 30s（Superheat=1）-> 门锁保持吸合，风阀/推杆开+排风机/循环风机开，满30s直接回 0-空闲
 */
void Update_Area_Cool_And_State(uint8_t ch, bool just_stopped)
{
	static bool     cool_timer_active[MAX_PID_CHANNEL] = {false};
	static uint32_t cool_start_tick[MAX_PID_CHANNEL]   = {0};
	uint32_t primask;
	float t;
	bool can_cool;

	if(ch >= MAX_PID_CHANNEL) return;

	primask = __get_PRIMASK();
	__disable_irq();

	if(PID_EN[ch])
	{
		// 进入老化中：清除结束降温计时器
		cool_timer_active[ch] = false;

		// 老化中防过冲排风：实测温度 > 设定温度 + 2℃ 开排风，降回 <= 设定温度 + 1℃ 关闭
		can_cool = Layer_Powered(ch) && !Power_Fault_Stop[ch]
		           && !E_Stop_Active() && !E_Stop_Latched();
		if(!can_cool)
		{
			ChannelConfig[ch].Superheat = false;
		}
		else
		{
			t = Heat_Layer_Temp(ch);
			if((t >= 0.0f) && (t > (SetPoint[ch] + 2.0f)))
			{
				ChannelConfig[ch].Superheat = true;
			}
			else if(ChannelConfig[ch].Superheat && ((t < 0.0f) || (t <= (SetPoint[ch] + 1.0f))))
			{
				ChannelConfig[ch].Superheat = false;
			}
		}
		Area_State_Array[ch] = AREA_RUN;
	}
	else
	{
		can_cool = Layer_Powered(ch) && !Power_Fault_Stop[ch]
		           && !E_Stop_Active() && !E_Stop_Latched();
		if(!can_cool)
		{
			cool_timer_active[ch]       = false;
			ChannelConfig[ch].Superheat = false;
		}
		else
		{
			// 老化刚结束：启动 30s 定时降温（若已在计时则不重复刷新起点）
			if(just_stopped && !cool_timer_active[ch])
			{
				cool_timer_active[ch] = true;
				cool_start_tick[ch]   = uwTick;
			}

			if(cool_timer_active[ch])
			{
				if((uwTick - cool_start_tick[ch]) >= COOL_DURATION_MS)
				{
					// 满 30s：直接结束降温，回 0-空闲（关排风/循环风机、关风阀推杆、解门锁）
					cool_timer_active[ch]       = false;
					ChannelConfig[ch].Superheat = false;
				}
				else
				{
					ChannelConfig[ch].Superheat = true;
				}
			}
			else
			{
				ChannelConfig[ch].Superheat = false;
			}
		}

		Area_State_Array[ch] = ChannelConfig[ch].Superheat ? AREA_STOP : AREA_WAIT;
	}

	if(!primask) __enable_irq();
}

bool Cool_Done(uint8_t ch)
{
	if(ch >= MAX_PID_CHANNEL) return true;
	return !ChannelConfig[ch].Superheat;
}

uint8_t Door_Change_Ch(void)  { return 0; }
uint8_t Door_Change_Val(void) { return 0; }

/***********************************************************************************************
 * 名    称: Area_Button_Process()
 * 功    能: 10ms 周期任务：急停消抖 + 三状态同步
 *           （门锁 Y04/Y05、门限位读取 0x04、三色灯/报警器 Y14~Y17 均开放由上位机控制）
 ***********************************************************************************************/
void Area_Button_Process(void)
{
	E_Stop_Scan_10ms();
	Update_Area_Cool_And_State(0, false);
	Report_Process();
}
