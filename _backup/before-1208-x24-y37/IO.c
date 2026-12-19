#include "IO.h"

/* 本文件中标注“新增逻辑”的段落，是“掌锐离线老化柜上3层”改造新增/改写的逻辑 */

/* ===================== 新增逻辑：掌锐离线老化柜上3层 IO 分配 =====================
 * 版本：老化柜温控板IO分配1201最新
 * 输入：X00 急停                      输出：Y00/Y02/Y04 1/2/3层热风机
 *       X01/X02 1层启动/停止                 Y01/Y03/Y05 1/2/3层门锁
 *       X03/X04 2层启动/停止                 Y06/Y07/Y10 1/2/3层排风机
 *       X05/X06 3层启动/停止                 Y11/Y12/Y13 1/2/3层启动灯
 *       X07/X10/X11 1/2/3层右关门限位        Y20/Y21/Y22 1/2/3层停止灯
 *       X12/X13/X14 1/2/3层热风机过载        Y25/Y26/Y27 3/2/1层加温（TIM8 PWM）
 *       X15/X16/X17 1/2/3层已上电            Y30/Y31/Y32 1/2/3层风阀
 *       X20 负载风机过载                     Y33/Y34/Y35 1/2/3层加热超温停止
 *       X21/X22/X23 1/2/3层左关门限位
 *                                            Y14/Y15/Y16 绿/黄/红灯
 *                                            Y17 负载排风机
 * 注：原“降温口开/关双继电器 + 开/关限位 + 换向延时”方案已按 1201 版 IO 表取消，
 *     Y30/Y31/Y32 改为单路风阀输出（无限位、无换向、无 30s 到位超时）。
 * ====================================================================== */


// 手动操作锁（按层，上3层=3通道）
static bool manual_op_lock[MAX_PID_CHANNEL] = {false, false, false};

// 新增逻辑：加热保护标志，1=该层需要强制停止加热（超温），由 TIM8 中断读取
bool Heat_Stop[MAX_PID_CHANNEL] = {false, false, false};
// 新增逻辑：运行中掉电/急停锁存标志（1=全关停机+解门锁，直到下次重新启动PID清除）
bool Power_Fault_Stop[MAX_PID_CHANNEL] = {false, false, false};

// 新增逻辑（1201 版 IO）：急停 50ms 消抖 + 独立锁存。
// 连续 5 次 * 10ms = 50ms 确认急停有效，防止接触器/风机电磁干扰毛刺误触发；
// 急停确认后三层全停 + 解门锁，松开后仍保持锁存，需急停松开且上位机下发 0x08 使能才复位。
#define ESTOP_DEBOUNCE_CNT  5U
static bool    e_stop_state   = false;  // 消抖后的急停实时状态（true=当前正按着急停）
static uint8_t e_stop_cnt     = 0;      // 10ms 消抖采样计数
static bool    e_stop_latched = false;  // 急停全局锁存标志

// 新增逻辑：内部函数前置声明
static void Valve_Set(uint8_t ch, uint8_t on);
static void Heat_Protect_Process(uint8_t ch);

//// 长按停止键锁定标记（防止长按过程中状态反复跳变）
//static bool stop_long_press_locked[4] = {false};
/***********************************************************************************************
 * 名    称: Set_One_IO_OUT()
 * 功    能: 设置个输出状态
 * 入口参数: uint8_t Chanle
 *					uint8_t EN
 * 出口参数: 无
***********************************************************************************************/

void Set_One_IO_OUT(uint8_t Chanle,uint8_t EN)
{
	/* 新增逻辑：输出表按“上3层”分配重排（序号与旧版一致，含义见 main.h） */
	switch(Chanle)
	{
		case 0:		Y00 = (EN != 0);	break;			//1层热风机
		case 1:		Y01 = ((EN != 0)&&(DOOR1_CLOSED));	break;	//1层门锁：左右两扇门均关紧后才能上锁
		case 2:		Y02 = (EN != 0);	break;					//2层热风机
		case 3:		Y03 = ((EN != 0)&&(DOOR2_CLOSED));	break;	//2层门锁：左右两扇门均关紧后才能上锁
		case 4:		Y04 = (EN != 0);	break;					//3层热风机
		case 5:		Y05 = ((EN != 0)&&(DOOR3_CLOSED));	break;	//3层门锁：左右两扇门均关紧后才能上锁
		case 6:		Y06 = (EN != 0);	break;			//1层排风机
		case 7:		Y07 = (EN != 0);	break;			//2层排风机
		case 8:		Y10 = (EN != 0);	break;			//3层排风机
		case 9:		Y11 = (EN != 0);	break;			//1层启动灯
		case 10:	Y12 = (EN != 0);	break;			//2层启动灯
		case 11:	Y13 = (EN != 0);	break;			//3层启动灯
		case 12:	Y14 = (EN != 0);	break;			//绿灯
		case 13:	Y15 = (EN != 0);	break;			//黄灯
		case 14:	Y16 = (EN != 0);	break;			//红灯
		case 15:	Y17 = (EN != 0);	break;			//负载排风机
		case 16:	Y20 = (EN != 0);	break;			//1层停止灯
		case 17:	Y21 = (EN != 0);	break;			//2层停止灯
		case 18:	Y22 = (EN != 0);	break;			//3层停止灯
//		case 20:	Y24 = (EN != 0);	break;			//4层加温（本机无4层，已停用）
//		case 21:	Y25 = (EN != 0);	break;			//3层加温（TIM8 PWM，不经IO表）
//		case 22:	Y26 = (EN != 0);	break;			//2层加温（TIM8 PWM，不经IO表）
//		case 23:	Y27 = (EN != 0);	break;			//1层加温（TIM8 PWM，不经IO表）
		
		case 24:	Y30 = (EN != 0);	break;			//1层风阀
		case 25:	Y31 = (EN != 0);	break;			//2层风阀
		case 26:	Y32 = (EN != 0);	break;			//3层风阀
		case 27:	Y33 = (EN != 0);	break;			//1层加热超温停止
		case 28:	Y34 = (EN != 0);	break;			//2层加热超温停止
		case 29:	Y35 = (EN != 0);	break;			//3层加热超温停止

	}
}

/***********************************************************************************************
 * 名    称: Set_All_IO_OUT()
 * 功    能: 设置所有输出状态
 * 入口参数: uint8_t* EN	
 * 出口参数: 无
***********************************************************************************************/

void Set_All_IO_OUT(uint8_t* EN)
{
	uint8_t OUT_EN;
	OUT_EN = *EN;
	Y00 =  ((OUT_EN & 0x01) != 0);
	Y01 =  ((OUT_EN & 0x02) != 0);
	Y02 =  ((OUT_EN & 0x04) != 0);
	Y03 =  ((OUT_EN & 0x08) != 0);
	Y04 =  ((OUT_EN & 0x10) != 0);
	Y05 =  ((OUT_EN & 0x20) != 0);
	Y06 =  ((OUT_EN & 0x40) != 0);
	Y07 =  ((OUT_EN & 0x80) != 0);
	OUT_EN = *(EN +1);	
	Y10 =  ((OUT_EN & 0x01) != 0);
	Y11 =  ((OUT_EN & 0x02) != 0);
	Y12 =  ((OUT_EN & 0x04) != 0);
	Y13 =  ((OUT_EN & 0x08) != 0);
	Y14 =  ((OUT_EN & 0x10) != 0);
	Y15 =  ((OUT_EN & 0x20) != 0);
	Y16 =  ((OUT_EN & 0x40) != 0);
	Y17 =  ((OUT_EN & 0x80) != 0);
	OUT_EN = *(EN +2);	
	Y20 =  ((OUT_EN & 0x01) != 0);
	Y21 =  ((OUT_EN & 0x02) != 0);
	Y22 =  ((OUT_EN & 0x04) != 0);
	OUT_EN = *(EN +3);	
	Y30 =  ((OUT_EN & 0x01) != 0);
	Y31 =  ((OUT_EN & 0x02) != 0);
	Y32 =  ((OUT_EN & 0x04) != 0);
	Y33 =  ((OUT_EN & 0x08) != 0);
	Y34 =  ((OUT_EN & 0x10) != 0);
	Y35 =  ((OUT_EN & 0x20) != 0);
}

/***********************************************************************************************
 * 名    称: Get_Out_IO()
 * 功    能: 获取输出状态
 * 入口参数: 无	
 * 出口参数: 无
***********************************************************************************************/

void Get_Out_IO(uint8_t* Data)
{
	uint8_t Status = 0;
	Status  = Read_Y35<<5;
	Status += Read_Y34<<4;	
	Status += Read_Y33<<3;
	Status += Read_Y32<<2;
	Status += Read_Y31<<1;
	Status += Read_Y30;	
	*Data++ = Status;
	Status = 0;	
	Status += Read_Y22<<2;
	Status += Read_Y21<<1;
	Status += Read_Y20;
	*Data++ = Status;
	Status = 0;
	Status = Read_Y17<<7;
	Status += Read_Y16<<6;
	Status += Read_Y15<<5;
	Status += Read_Y14<<4;	
	Status += Read_Y13<<3;
	Status += Read_Y12<<2;
	Status += Read_Y11<<1;
	Status += Read_Y10;	
	*Data++ = Status;
	Status = 0;
	Status = Read_Y07<<7;
	Status += Read_Y06<<6;
	Status += Read_Y05<<5;
	Status += Read_Y04<<4;	
	Status += Read_Y03<<3;
	Status += Read_Y02<<2;
	Status += Read_Y01<<1;
	Status += Read_Y00;
	*Data = Status;	
}

/***********************************************************************************************
 * 名    称: Get_In_IO()
 * 功    能: 获取入状态
 * 入口参数: 无	
 * 出口参数: 无
***********************************************************************************************/

/* ===== 新增逻辑：输入位图按 1203 版更新（X20=负载风机过载，X21~X23=1~3层左门限位） ===== */
void Get_In_IO(uint8_t* Data)
{
	uint8_t Status = 0;

	/* Data[0]：X23..X20（X24~X27 未使用恒为 0） */
	Status  = X23<<3;	//X23 3层左关门限位
	Status += X22<<2;	//X22 2层左关门限位
	Status += X21<<1;	//X21 1层左关门限位
	Status += X20;		//X20 负载风机过载
	*Data++ = Status;

	/* Data[1]：X17..X10 */
	Status = X17<<7;	//X17 3层已上电
	Status += X16<<6;	//X16 2层已上电
	Status += X15<<5;	//X15 1层已上电
	Status += X14<<4;	//X14 3层热风机过载
	Status += X13<<3;	//X13 2层热风机过载
	Status += X12<<2;	//X12 1层热风机过载
	Status += X11<<1;	//X11 3层关门限位
	Status += X10;		//X10 2层关门限位
	*Data++ = Status;

	/* Data[2]：X07..X00 */
	Status = X07 <<7;	//X07 1层关门限位
	Status += X06 <<6;	//X06 3层停止
	Status += X05 <<5;	//X05 3层启动
	Status += X04 <<4;	//X04 2层停止
	Status += X03 <<3;	//X03 2层启动
	Status += X02 <<2;	//X02 1层停止
	Status += X01 <<1;	//X01 1层启动
	Status += X00;		//X00 急停（1=急停按下）
	*Data = Status;
}

/* ===== 新增逻辑：信号处理改为 3 层版（急停 / 加热超温 / 风机过载 / 掉电） ===== */
/***********************************************************************************************
 * 名    称: Signal_Dispose()
 * 功    能: 信号处理
 * 入口参数: 无	
 * 出口参数: 无
***********************************************************************************************/

void Signal_Dispose()
{
	static bool pid_last_status[MAX_PID_CHANNEL] = {false, false, false};
	uint8_t ch = 0;

	// ---------- 0. 急停（X00）：三层全停 + 解门锁，锁存到上位机重新使能 ----------
	if(E_Stop_Active()) e_stop_latched = true;
	if(e_stop_latched)
	{
		for(ch = 0; ch < MAX_PID_CHANNEL; ch++)
		{
			if(PID_EN[ch])
			{
				__disable_irq();
				PID_EN[ch]   = false;
				__HAL_TIM_SET_COMPARE(&htim8, ChannelConfig[ch].PWM_Channel, 0);
				PidCh[ch].SumError = 0.0f;
				__enable_irq();

				Clear_Manual_Op_Lock(ch);
			}
			// 急停全关：不加热也不降温，状态回到 0-空闲（双灯灭、门解锁；不写 SYS_Status，避免覆盖已有故障码）
			ChannelConfig[ch].Superheat = false;
			Area_State_Array[ch] = AREA_WAIT;
			Set_SafeOut(ChannelConfig[ch].SafeOut, false);   // 解门锁，允许开门
			Valve_Set(ch, 0);                                // 关风阀
			switch(ch)
			{
				case 0: Y00 = 0; Y06 = 0; break;             // 关热风机 + 排风机
				case 1: Y02 = 0; Y07 = 0; break;
				case 2: Y04 = 0; Y10 = 0; break;
				default: break;
			}
		}
	}


	// -------------------------- 1. PID使能状态变化检测（核心保护） --------------------------
	for(ch = 0; ch < MAX_PID_CHANNEL; ch++)
	{
		if(PID_EN[ch] != pid_last_status[ch])
		{
			__disable_irq();
			pid_last_status[ch] = PID_EN[ch];
			__enable_irq();

			if(PID_EN[ch] == true)
			{
				Power_Fault_Stop[ch] = false;     // 重新启动该层时清除掉电/烟感故障锁存
				SYS_Status = SYS_OK;              // 有通道使能则系统状态正常
				switch(ch)                        // 老化开始即打开循环风机
				{
					case 0: Y00 = 1; break;       //1层热风机
					case 1: Y02 = 1; break;       //2层热风机
					case 2: Y04 = 1; break;       //3层热风机
					default: break;
				}
			}
			else
			{
				// 该通道失能：若无需降温才关闭循环风机；若进入 2-降温中则保持循环风机开启加速降温
				if(Cool_Done(ch) || !Layer_Powered(ch))
				{
					Set_SafeOut(ChannelConfig[ch].SafeOut, false);
					switch(ch)
					{
						case 0: Y00 = 0; break;
						case 1: Y02 = 0; break;
						case 2: Y04 = 0; break;
						default: break;
					}
				}
			}
		}
	}

	// -------------------------- 2. 加热超温停止（只停加热，风机继续） --------------------------
	for(ch = 0; ch < MAX_PID_CHANNEL; ch++)
	{
		Heat_Protect_Process(ch);
	}

	// -------------------------- 3. 热风机过载（X12/X13/X14）→ 逐层独立停加热、关热风机 --------------------------
	{
		static uint8_t fan_ol_cnt[MAX_PID_CHANNEL] = {0, 0, 0};
		for(ch = 0; ch < MAX_PID_CHANNEL; ch++)
		{
			bool fan_ol = (ch == 0) ? (X12 != 0) : ((ch == 1) ? (X13 != 0) : (X14 != 0));
			if(fan_ol)
			{
				if(fan_ol_cnt[ch] < 2) fan_ol_cnt[ch]++;      // 连续 2 次*70ms 消抖确认
				if(fan_ol_cnt[ch] >= 2)
				{
					bool was_en;
					__disable_irq();
					was_en = PID_EN[ch];
					PID_EN[ch] = false;                       // 故障层停PID并立即关加热PWM
					__HAL_TIM_SET_COMPARE(&htim8, ChannelConfig[ch].PWM_Channel, 0);
					PidCh[ch].SumError = 0.0f;
					__enable_irq();
					Update_Area_Cool_And_State(ch, was_en);   // 若高于 CoolPoint 自动进入 2-降温中，否则 0-空闲

					switch(ch)
					{
						case 0: SYS_Status = SYS_FAN1_ERR; Y00 = 0; break;
						case 1: SYS_Status = SYS_FAN2_ERR; Y02 = 0; break;
						case 2: SYS_Status = SYS_FAN3_ERR; Y04 = 0; break;
						default: break;
					}
				}
			}
			else
			{
				fan_ol_cnt[ch] = 0;
			}
		}
	}

	// -------------------------- 3b. 负载风机过载（X20）→ 关负载排风机 Y17 + 停三层老化加热 + 报 0x09 --------------------------
	{
		static uint8_t load_ol_cnt = 0;
		if(LOAD_FAN_OL)
		{
			if(load_ol_cnt < 2) load_ol_cnt++;                // 连续 2 次*70ms 消抖确认
			if(load_ol_cnt >= 2)
			{
				Y17 = 0;                                      // 立即关闭负载排风机
				for(ch = 0; ch < MAX_PID_CHANNEL; ch++)
				{
					bool was_en;
					__disable_irq();
					was_en = PID_EN[ch];
					PID_EN[ch] = false;                       // 三层停止老化加热
					__HAL_TIM_SET_COMPARE(&htim8, ChannelConfig[ch].PWM_Channel, 0);
					PidCh[ch].SumError = 0.0f;
					__enable_irq();
					Update_Area_Cool_And_State(ch, was_en);   // 高温层进入 2-降温中排风散热，常温层回 0-空闲
				}
				SYS_Status = SYS_LOAD_FAN_ERR;                // 0x09 负载风机过载
			}
		}
		else
		{
			load_ol_cnt = 0;
		}
	}

	// -------------------------- 4. 运行中掉电 / 烟感异常（X15/X16/X17）→ 全关停机 + 解门锁 --------------------------
	{
		static uint8_t pwr_loss_cnt[MAX_PID_CHANNEL] = {0, 0, 0};
		for(ch = 0; ch < MAX_PID_CHANNEL; ch++)
		{
			if(PID_EN[ch] && (PID_Early[ch] == 0) && !Layer_Powered(ch))
			{
				if(pwr_loss_cnt[ch] < 3) pwr_loss_cnt[ch]++;   // 连续3次*70ms≈210ms消抖确认
				if(pwr_loss_cnt[ch] >= 3)
				{
					__disable_irq();
					PID_EN[ch] = false;                        // 停PID
					Power_Fault_Stop[ch] = true;               // 锁存全关状态（防回弹误开排风/门锁）
					ChannelConfig[ch].Superheat = false;       // 关排风与风阀请求
					Area_State_Array[ch] = AREA_WAIT;          // 全关停机：0-空闲（双灯灭、门解锁）
					__HAL_TIM_SET_COMPARE(&htim8, ChannelConfig[ch].PWM_Channel, 0); // 立即关加热PWM
					PidCh[ch].SumError = 0.0f;
					__enable_irq();

					Clear_Manual_Op_Lock(ch);
					Set_SafeOut(ChannelConfig[ch].SafeOut, false); // 释放门锁
					Valve_Set(ch, 0);                     // 风阀关闭

					switch(ch)
					{
						case 0: SYS_Status = SYS_SMOKE1_ERR; Y00 = 0; Y06 = 0; break;
						case 1: SYS_Status = SYS_SMOKE2_ERR; Y02 = 0; Y07 = 0; break;
						case 2: SYS_Status = SYS_SMOKE3_ERR; Y04 = 0; Y10 = 0; break;
						default: break;
					}
				}
			}
			else
			{
				pwr_loss_cnt[ch] = 0;
			}
		}
	}
}


/* ==================== 新增逻辑：风阀输出（1201 版 IO 表） ==================== */
/* 每层风阀只有一路输出（Y30/Y31/Y32），没有“关”输出、没有开/关限位，
   因此不需要换向互锁、500ms 换向延时和 30s 到位超时，直接跟随 Superheat 请求。 */
static void Valve_Set(uint8_t ch, uint8_t on)
{
	switch(ch)
	{
		case 0: VALVE1_OUT = (on != 0); break;
		case 1: VALVE2_OUT = (on != 0); break;
		case 2: VALVE3_OUT = (on != 0); break;
		default: break;
	}
}

/* ====================== 新增逻辑：加热超温停止 ====================== */
/* 1201 版 IO 表取消了加热过载输入（原 X26/X27/X00），因此加热保护只剩
   “实测温度 >= 设定温度 + HEAT_OT_MARGIN_C”这一条判据。 */
static float Heat_Layer_Temp(uint8_t ch)
{
	uint8_t idx = PidCh[ch].PT100_Chan;

	if(idx >= PT100_MAX_CHANNEL) return -1.0f;   // 采集通道非法
	return (float)TempValue_Avg[idx] / 100.0f;
}

/* 加热超温停止输出 + 强制停加热标志（风机照常运行） */
static void Heat_Protect_Process(uint8_t ch)
{
	bool stop = false;

	if(E_Stop_Active() || E_Stop_Latched())
	{
		stop = true;                   // 急停：同时驱动该层加热硬切断输出（Y33/Y34/Y35）
	}
	else                           // 超温：实测温度 >= HEAT_OT_LIMIT_C（110℃，无论是否使能PID均硬切断）
	{
		float t = Heat_Layer_Temp(ch);
		if((t >= 0.0f) && (t >= HEAT_OT_LIMIT_C))
		{
			stop = true;
			if(PID_EN[ch])         // 老化中触发极端超温：直接停该层 PID 转 2-降温中强排，不自动恢复加热
			{
				__disable_irq();
				PID_EN[ch] = false;
				__HAL_TIM_SET_COMPARE(&htim8, ChannelConfig[ch].PWM_Channel, 0);
				PidCh[ch].SumError = 0.0f;
				__enable_irq();
				Update_Area_Cool_And_State(ch, true);
			}
		}
	}

	Heat_Stop[ch] = stop;

	/* 输出逻辑取反（失电保护）：正常=1（允许加热），超温/急停=0（切断加热） */
	switch(ch)
	{
		case 0: HEAT1_OT_STOP = !stop; break;
		case 1: HEAT2_OT_STOP = !stop; break;
		case 2: HEAT3_OT_STOP = !stop; break;
		default: break;
	}
}

/* ===== 新增逻辑：排风散热 = 排风机 + 风阀（3 层版） ===== */
/***********************************************************************************************
 * 名    称: Radiating()
 * 功    能: 排风散热
 * 入口参数: 无	
 * 出口参数: 无
*  控    制:Y06/Y07/Y10 排风机 + Y30/Y31/Y32 风阀，随超温状态动作
***********************************************************************************************/

void Radiating()
{
	uint8_t ch;

	for(ch = 0; ch < MAX_PID_CHANNEL; ch++)
	{
		bool superheat;
		bool fan_ol;
		bool circ_on;
		// 每 70ms 实时刷新降温滞回与三状态，温度降到 <= CoolPoint 时立即关排风/风阀并切回 0-空闲
		Update_Area_Cool_And_State(ch, false);
		superheat = ChannelConfig[ch].Superheat;
		fan_ol = (ch == 0) ? (X12 != 0) : ((ch == 1) ? (X13 != 0) : (X14 != 0));
		// 循环热风机：1-老化中 或 2-降温中 均开启（无过载/断电/急停），回到 0-空闲 自动关闭
		circ_on = (PID_EN[ch] || superheat) && !fan_ol && Layer_Powered(ch)
		          && !Power_Fault_Stop[ch] && !E_Stop_Active() && !E_Stop_Latched();

		// 排风机 + 循环热风机
		switch(ch)
		{
			case 0: Y06 = superheat ? 1 : 0; Y00 = circ_on ? 1 : 0; break;   //1层排风机 + 1层热风机
			case 1: Y07 = superheat ? 1 : 0; Y02 = circ_on ? 1 : 0; break;   //2层排风机 + 2层热风机
			case 2: Y10 = superheat ? 1 : 0; Y04 = circ_on ? 1 : 0; break;   //3层排风机 + 3层热风机
			default: break;
		}

		// 风阀：超温时开、恢复后关（单路输出，无换向/限位/超时）
		Valve_Set(ch, superheat);
	}

	// 负载区排风（负载风机过载 X20 或急停时强制关停 Y17）
	if(LOAD_FAN_OL || E_Stop_Active() || E_Stop_Latched())
		Y17 = 0;
	else if(Temp_Array[0] > PF_Temp*100 + 400)
		Y17 = 1;
	else if(Temp_Array[0] < PF_Temp*100 - 400)
		Y17 = 0;
}


// -------------------------- 按键消抖（静态函数，仅IO.c可见） --------------------------
static bool Key_Debounce(GPIO_TypeDef *gpio_port, uint16_t gpio_pin)
{
    static uint8_t key_buf[16] = {0};  // 消抖缓冲区（按引脚索引）
    uint8_t pin_idx = 0;
    
    // 将GPIO_PIN_x转换为索引（如GPIO_PIN_1→1）
    for(pin_idx = 0; pin_idx < 16; pin_idx++)
    {
        if(gpio_pin == (1 << pin_idx)) break;
    }
    
    // 读取引脚状态：低电平（按下）→1，高电平（释放）→0
    uint8_t pin_status = (HAL_GPIO_ReadPin(gpio_port, gpio_pin) == GPIO_PIN_RESET) ? 1 : 0;
    key_buf[pin_idx] = (key_buf[pin_idx] << 1) | pin_status;
    
    // 消抖判定：连续8次读取为1（按下）、0（释放）
    if(key_buf[pin_idx] == 0x00) return false;  // 释放
    if(key_buf[pin_idx] == 0xFF) return true;   // 按下
    return false;                               // 抖动中
}

/* ===== 新增逻辑（1201 版 IO）：急停 10ms 消抖扫描与对外接口 ===== */
static void E_Stop_Scan_10ms(void)
{
	if(E_STOP_INPUT != 0)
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

bool E_Stop_Active(void)   { return e_stop_state; }          // 1=消抖后急停正在按下
bool E_Stop_Latched(void)  { return e_stop_latched; }
void E_Stop_Clear_Latch(void)
{
	if(!e_stop_state)
	{
		e_stop_latched = false;                              // 仅在急停已松开时允许解除锁存
	}
}

// 手动操作锁（每层一个，标记是否由按键手动设置状态）
// 清除指定通道的手动操作锁
void Clear_Manual_Op_Lock(uint8_t ch)
{
    // 校验通道合法性，避免数组越界    
    if(ch >= MAX_PID_CHANNEL) return;      //
    
    __disable_irq(); // 临界区保护
    manual_op_lock[ch] = false;
    __enable_irq();
}

// 可选：设置指定通道的手动操作锁（如果其他文件需要上锁）
void Set_Manual_Op_Lock(uint8_t ch)
{
    if(ch >= MAX_PID_CHANNEL) return;     //
    
    __disable_irq();
    manual_op_lock[ch] = true;
    __enable_irq();
}
// 获取指定通道的手动操作锁状态
bool Get_Manual_Op_Lock(uint8_t ch)
{
    // 定义默认返回值，兜底（非法通道默认返回解锁状态false）
    bool lock_state = false;
    
    // 校验通道合法性（与清除/设置函数保持一致）
    if(ch < MAX_PID_CHANNEL)            //
    {
        __disable_irq(); // 临界区保护：防止读取时变量被中断修改
        lock_state = manual_op_lock[ch]; // 读取指定通道的锁状态
        __enable_irq(); // 释放临界区
    }
    
    // 非法通道直接返回默认值false，与清除/设置函数的容错逻辑一致
    return lock_state;
}

/* ===== 新增逻辑：该层是否已上电（X15/X16/X17：1=已上电，0=急停/断电） ===== */
bool Layer_Powered(uint8_t ch)
{
	switch(ch)
	{
		case 0: return (LAYER1_POWERED != 0);
		case 1: return (LAYER2_POWERED != 0);
		case 2: return (LAYER3_POWERED != 0);
		default: return false;
	}
}

/* ===== 新增逻辑：三状态与降温滞回统一刷新 =====
 * 0 - 空闲  (AREA_WAIT)：PID_EN=0 且无需降温（温度 <= CoolPoint，或未上电/急停/掉电全关） -> 双灯灭，门解锁
 * 1 - 老化中(AREA_RUN) ：PID_EN=1 -> 绿灯亮，门上锁，加热+热风机开
 * 2 - 降温中(AREA_STOP)：PID_EN=0 且正在排风降温（Superheat=1） -> 红灯亮，门保持上锁，排风机+风阀开
 */
void Update_Area_Cool_And_State(uint8_t ch, bool just_stopped)
{
	uint32_t primask;
	float t;
	bool can_cool;

	if(ch >= MAX_PID_CHANNEL) return;

	primask = __get_PRIMASK();
	__disable_irq();

	if(PID_EN[ch])
	{
		// 老化中（1-老化中）：恢复 V4.2 防过冲排风逻辑
		// 实测温度 > 设定温度 + 2℃ 时开排风机+风阀并清积分；降回 <= 设定温度 时关闭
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
		Area_State_Array[ch] = AREA_RUN;           // 1 - 老化中（绿灯保持常亮）
	}
	else
	{
		can_cool = Layer_Powered(ch) && !Power_Fault_Stop[ch]
		           && !E_Stop_Active() && !E_Stop_Latched();
		if(!can_cool)
		{
			ChannelConfig[ch].Superheat = false;
		}
		else
		{
			t = Heat_Layer_Temp(ch);               // 非法通道返回 -1.0f
			if((t < 0.0f) || (t <= CoolPoint[ch]))
			{
				ChannelConfig[ch].Superheat = false;   // 已降到 <= CoolPoint：降温完成
			}
			else if(just_stopped)
			{
				ChannelConfig[ch].Superheat = true;    // 仅在刚结束老化（>CoolPoint）时进入 2-降温中；空闲态绝不自动开排风
			}
		}

		if(ChannelConfig[ch].Superheat)
		{
			Area_State_Array[ch] = AREA_STOP;      // 2 - 降温中
		}
		else
		{
			Area_State_Array[ch] = AREA_WAIT;      // 0 - 空闲
		}
	}

	if(!primask) __enable_irq();
}

/* ===== 新增逻辑：降温是否已完成（与 Superheat 滞回保持一致，防临界温度门锁/指示灯抖动） ===== */
bool Cool_Done(uint8_t ch)
{
	if(ch >= MAX_PID_CHANNEL) return true;
	return !ChannelConfig[ch].Superheat;
}

/* ===== 新增逻辑：启动键按下瞬间只上报一次（检测上升沿） ===== */
void Report_Start_Edge(uint8_t ch, bool pressed)
{
	static bool last[MAX_PID_CHANNEL] = {false, false, false};

	if(ch >= MAX_PID_CHANNEL) return;

	if(pressed && !last[ch])               // 按下瞬间只报一次
	{
		last[ch] = true;
		Report_Button_Change(ch, 1);       // 1=启动键
	}
	else if(!pressed)
	{
		last[ch] = false;                  // 松开，等待下次按下
	}
}

/* ===== 新增逻辑：左右双门关门状态变化检测（右:X07/X10/X11 + 左:X21/X22/X23） ===== */
/* 本次发生变化的层号和状态（给上报用：左右两扇门均关到位=1，任一扇打开=0） */
static uint8_t door_chg_ch  = 0;
static uint8_t door_chg_val = 0;

uint8_t Door_Change_Ch(void)  { return door_chg_ch;  }
uint8_t Door_Change_Val(void) { return door_chg_val; }

static void Door_State_Check(void)
{
	static uint8_t  last_door = 0xFF;                      // 0xFF = 还没读过
	static uint8_t  inited    = 0;                         // 0 = 首次进入
	static uint32_t chg_tick[MAX_PID_CHANNEL] = {0, 0, 0}; // 该层"开始变化"的时刻
	uint8_t door_now = 0;
	uint8_t ch;

	if(DOOR1_CLOSED) door_now |= 0x01;
	if(DOOR2_CLOSED) door_now |= 0x02;
	if(DOOR3_CLOSED) door_now |= 0x04;

	if(!inited)                                // 上电后第一次只记录，不上报
	{
		last_door = door_now;
		inited    = 1;
		return;
	}

	// 新增逻辑：关门消抖——某层状态发生变化后，需稳定保持 DOOR_DEBOUNCE_MS 才确认
	for(ch = 0; ch < MAX_PID_CHANNEL; ch++)
	{
		if((door_now & (1u << ch)) == (last_door & (1u << ch)))
		{
			chg_tick[ch] = 0;                  // 又变回去了，重新计时
			continue;
		}

		if(chg_tick[ch] == 0)                  // 第一次发现不一致，开始计时
		{
			chg_tick[ch] = uwTick;
			continue;
		}

		if((uwTick - chg_tick[ch]) < DOOR_DEBOUNCE_MS)
		{
			continue;                          // 还在消抖窗口内
		}

		// 稳定超过消抖时间 -> 确认这一层变了
		chg_tick[ch] = 0;
		last_door ^= (1u << ch);
		door_chg_ch  = ch;
		door_chg_val = (door_now & (1u << ch)) ? 1 : 0;
		Report_Door_Change();
		return;                                // 一次只报一层，其余层下个周期处理
	}
}

// 区域按钮处理
void Area_Button_Process(void)
{
    uint8_t ch;
    E_Stop_Scan_10ms();   // 新增逻辑：10ms 急停输入消抖采样（50ms 确认）
    
    for(ch = 0; ch < MAX_PID_CHANNEL; ch++)
    {
        Area_State_E cur_state;
        bool start_pressed;
        bool stop_key_pressed;

        // 1. 启动按钮：仅消抖并通过 0xF0 上报给上位机（不再本地虚改状态/假亮灯）
        start_pressed = Key_Debounce(START_BTN_PORT(ch), START_BTN_PIN(ch));
        Report_Start_Edge(ch, start_pressed);

        // 2. 停止按钮：仅消抖并在按下瞬间通过 0xF0 上报给上位机（与启动键一致，不作本地动作）
        stop_key_pressed = Key_Debounce(STOP_BTN_PORT(ch), STOP_BTN_PIN(ch));
        if(stop_key_pressed != Stop_Key_State[ch])
        {
            Stop_Key_State[ch] = stop_key_pressed;
            if(stop_key_pressed)
            {
                Report_Button_Change(ch, 2);        // 停止键按下上报 0xF0
            }
        }

        // 3. 实时同步三状态：0-空闲 / 1-老化中 / 2-降温中
        Update_Area_Cool_And_State(ch, false);
        cur_state = Area_State_Array[ch];

        // 4. 面板指示灯严格跟随真实三状态：0-空闲(双灯灭) / 1-老化中(绿灯亮) / 2-降温中(红灯亮)
        if(cur_state == AREA_WAIT)
        {
            Set_One_IO_OUT(START_LED_PIN(ch), 0);
            Set_One_IO_OUT(STOP_LED_PIN(ch), 0);
        }
        else if(cur_state == AREA_RUN)
        {
            Set_One_IO_OUT(START_LED_PIN(ch), 1);
            Set_One_IO_OUT(STOP_LED_PIN(ch), 0);
        }
        else // AREA_STOP (2 - 降温中)
        {
            Set_One_IO_OUT(START_LED_PIN(ch), 0);
            Set_One_IO_OUT(STOP_LED_PIN(ch), 1);
        }

        // 5. 电磁门锁逻辑：1-老化中 与 2-降温中 上锁（门关好时吸合）；0-空闲 或 未上电/急停/掉电 解锁
        if(cur_state == AREA_WAIT || !Layer_Powered(ch)
           || Power_Fault_Stop[ch] || E_Stop_Active() || E_Stop_Latched())
        {
            Set_One_IO_OUT(LOCK_PIN(ch), 0);
        }
        else
        {
            Set_One_IO_OUT(LOCK_PIN(ch), 1);
        }
    }

    Door_State_Check();   // 新增逻辑：关门状态变化检测
    Report_Process();     // 新增逻辑：发送 / 重发上报帧
}
