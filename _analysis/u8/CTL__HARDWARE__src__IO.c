#include "IO.h"

/* 本文件中标注“新增逻辑”的段落，是“掌锐离线老化柜上3层”改造新增/改写的逻辑 */

/* ===================== 新增逻辑：掌锐离线老化柜上3层 IO 分配 =====================
 * 输入：X00 3层加热过载           输出：Y00/Y02/Y04 1/2/3层热风机
 *       X01/X02 1层启动/停止             Y01/Y03/Y05 1/2/3层门锁
 *       X03/X04 2层启动/停止             Y06/Y07/Y10 1/2/3层排风机
 *       X05/X06 3层启动/停止             Y11/Y12/Y13 1/2/3层启动灯
 *       X07/X10/X11 1/2/3层关门限位      Y20/Y21/Y22 1/2/3层停止灯
 *       X12/X13/X14 1/2/3层热风机过载    Y25/Y26/Y27 3/2/1层加温（TIM8 PWM）
 *       X15/X16/X17 1/2/3层已上电        Y30/Y31/Y32 1/2/3层降温口开
 *       X20/X21 1层降温口关/开限位       Y36/Y37/Y23 1/2/3层降温口关
 *       X22/X23 2层降温口关/开限位       Y33/Y34/Y35 1/2/3层加热超温停止
 *       X24/X25 3层降温口关/开限位       Y14/Y15/Y16 绿/黄/红灯
 *       X26/X27 1/2层加热过载            Y17 负载排风机
 * ====================================================================== */


// 手动操作锁（按层，上3层=3通道）
static bool manual_op_lock[MAX_PID_CHANNEL] = {false, false, false};
static bool is_stop_long_pressing[MAX_PID_CHANNEL] = {false, false, false}; // 长按中标记
static bool key_operated = false; // 全局按键操作标记（可选：按需求调整）

// 新增逻辑：加热保护标志，1=该层需要强制停止加热（加热过载 / 超温），由 TIM8 中断读取
bool Heat_Stop[MAX_PID_CHANNEL] = {false, false, false};
// 新增逻辑：运行中掉电/烟感跳闸锁存标志（1=全关停机+解门锁，直到下次重新启动PID清除）
bool Power_Fault_Stop[MAX_PID_CHANNEL] = {false, false, false};

// 新增逻辑：内部函数前置声明
static void Damper_Process(uint8_t ch);
static void Damper_Force_Stop(uint8_t ch);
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
		case 1:		Y01 = ((EN != 0)&&(X07));	break;	//1层门锁：门关紧后才能上锁
		case 2:		Y02 = (EN != 0);	break;			//2层热风机
		case 3:		Y03 = ((EN != 0)&&(X10));	break;	//2层门锁：门关紧后才能上锁
		case 4:		Y04 = (EN != 0);	break;			//3层热风机
		case 5:		Y05 = ((EN != 0)&&(X11));	break;	//3层门锁：门关紧后才能上锁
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
		case 19:	Y23 = (EN != 0);	break;			//3层降温口关
//		case 20:	Y24 = (EN != 0);	break;			//4层加温（本机无4层，已停用）
//		case 21:	Y25 = (EN != 0);	break;			//3层加温（TIM8 PWM，不经IO表）
//		case 22:	Y26 = (EN != 0);	break;			//2层加温（TIM8 PWM，不经IO表）
//		case 23:	Y27 = (EN != 0);	break;			//1层加温（TIM8 PWM，不经IO表）
		
		case 24:	Y30 = (EN != 0);	break;			//1层降温口开
		case 25:	Y31 = (EN != 0);	break;			//2层降温口开
		case 26:	Y32 = (EN != 0);	break;			//3层降温口开
		case 27:	Y33 = (EN != 0);	break;			//1层加热超温停止
		case 28:	Y34 = (EN != 0);	break;			//2层加热超温停止
		case 29:	Y35 = (EN != 0);	break;			//3层加热超温停止
		case 30:	Y36 = (EN != 0);	break;			//1层降温口关
		case 31:	Y37 = (EN != 0);	break;			//2层降温口关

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
	Y23 =  ((OUT_EN & 0x08) != 0);
	OUT_EN = *(EN +3);	
	Y30 =  ((OUT_EN & 0x01) != 0);
	Y31 =  ((OUT_EN & 0x02) != 0);
	Y32 =  ((OUT_EN & 0x04) != 0);
	Y33 =  ((OUT_EN & 0x08) != 0);
	Y34 =  ((OUT_EN & 0x10) != 0);
	Y35 =  ((OUT_EN & 0x20) != 0);
	Y36 =  ((OUT_EN & 0x40) != 0);
	Y37 =  ((OUT_EN & 0x80) != 0);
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
	Status  = Read_Y37<<7;
	Status += Read_Y36<<6;
	Status += Read_Y35<<5;
	Status += Read_Y34<<4;	
	Status += Read_Y33<<3;
	Status += Read_Y32<<2;
	Status += Read_Y31<<1;
	Status += Read_Y30;	
	*Data++ = Status;
	Status = 0;	
	Status += Read_Y23<<3;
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

/* ===== 新增逻辑：输入位图含义按“上3层”更新（位序不变） ===== */
void Get_In_IO(uint8_t* Data)
{
	uint8_t Status = 0;
	Status = X27<<7;	//X27 2层加热过载
	Status += X26<<6;	//X26 1层加热过载
	Status += X25<<5;	//X25 3层降温口开限位
	Status += X24<<4;	//X24 3层降温口关限位
	Status += X23<<3;	//X23 2层降温口开限位
	Status += X22<<2;	//X22 2层降温口关限位
	Status += X21<<1;	//X21 1层降温口开限位
	Status += X20;		//X20 1层降温口关限位
	*Data++ = Status;
	Status = 0;
	Status = X17<<7;	//X17 3层已上电
	Status += X16<<6;	//X16 2层已上电
	Status += X15<<5;	//X15 1层已上电
	Status += X14<<4;	//X14 3层热风机过载
	Status += X13<<3;	//X13 2层热风机过载
	Status += X12<<2;	//X12 1层热风机过载
	Status += X11<<1;	//X11 3层关门限位
	Status += X10;		//X10 2层关门限位
	*Data++ = Status;
	Status = 0;
	Status = X07 <<7;	  //X07 1层关门限位
	Status += X06 <<6;	//X06 3层停止
	Status += X05 <<5;	//X05 3层启动
	Status += X04 <<4;	//X04 2层停止
	Status += X03 <<3;	//X03 2层启动
	Status += X02 <<2;	//X02 1层停止
	Status += X01 <<1;	//X01 1层启动
	Status += X00;		//X00 3层加热过载
	*Data = Status;	
}

/* ===== 新增逻辑：信号处理改为 3 层版（加热过载 / 超温停止 / 风机过载） ===== */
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
				// 该通道失能：关闭循环风机；安全门等降到"降温目标温度"（或该层急停断电）再释放
				if(Cool_Done(ch) || !Layer_Powered(ch))
				{
					Set_SafeOut(ChannelConfig[ch].SafeOut, false);
				}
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

	// -------------------------- 2. 加热过载 / 超温停止（只停加热，风机继续） --------------------------
	for(ch = 0; ch < MAX_PID_CHANNEL; ch++)
	{
		Heat_Protect_Process(ch);
	}

	// -------------------------- 3. 热风机过载（X12/X13/X14）→ 逐层独立停机 --------------------------
	for(ch = 0; ch < MAX_PID_CHANNEL; ch++)
	{
		bool fan_ol = (ch == 0) ? (X12 != 0) : ((ch == 1) ? (X13 != 0) : (X14 != 0));
		if(fan_ol)
		{
			__disable_irq();
			PID_EN[ch] = false;                  // 故障层停止PID
			__enable_irq();

			switch(ch)
			{
				case 0: SYS_Status = SYS_FAN1_ERR; break;
				case 1: SYS_Status = SYS_FAN2_ERR; break;
				case 2: SYS_Status = SYS_FAN3_ERR; break;
				default: break;
			}

			// 方案A：不强制关 Superheat，允许排风机和降温口按温度继续散热（避免与TIM8打架）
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
					Area_State_Array[ch] = AREA_STOP;          // 区域状态置停止
					__HAL_TIM_SET_COMPARE(&htim8, ChannelConfig[ch].PWM_Channel, 0); // 立即关加热PWM
					PidCh[ch].SumError = 0.0f;
					__enable_irq();

					Clear_Manual_Op_Lock(ch);
					ChannelConfig[ch].Superheat = false;       // 关排风与降温口请求
					Set_SafeOut(ChannelConfig[ch].SafeOut, false); // 释放门锁
					Damper_Force_Stop(ch);                     // 降温口开/关输出全停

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


/* ==================== 新增逻辑：降温口开/关时序控制 ==================== */
/* 每层降温口：一路“开”继电器 + 一路“关”继电器，配开/关限位开关。
   规则：超温排风(Superheat)=开，恢复=关；开/关互锁；限位到位即停；
         换向需间隔 DAMPER_REVERSE_DELAY；超时未到位则停机并锁存故障，
         等需求反向后才重新动作，避免继电器反复抽动。 */
typedef struct
{
	uint8_t  state;       // 0=空闲, 1=正在开, 2=正在关
	uint8_t  fault;       // 1=到位超时（锁存）
	uint8_t  last_dir;    // 上次动作方向 0=无,1=开,2=关
	uint32_t start_tick;  // 本次动作开始时间
	uint32_t stop_tick;   // 上次停止时间
} Damper_Ctrl_t;

static Damper_Ctrl_t Damper[MAX_PID_CHANNEL];

static void Damper_Set_Out(uint8_t ch, uint8_t open_en, uint8_t close_en)
{
	switch(ch)
	{
		case 0: DMP1_OPEN_OUT = open_en; DMP1_CLOSE_OUT = close_en; break;
		case 1: DMP2_OPEN_OUT = open_en; DMP2_CLOSE_OUT = close_en; break;
		case 2: DMP3_OPEN_OUT = open_en; DMP3_CLOSE_OUT = close_en; break;
		default: break;
	}
}

static void Damper_Force_Stop(uint8_t ch)
{
	if(ch >= MAX_PID_CHANNEL) return;
	Damper_Set_Out(ch, 0, 0);
	Damper[ch].state = 0;
}

static bool Damper_Open_Limit(uint8_t ch)
{
	switch(ch)
	{
		case 0: return (DMP1_OPEN_LIM != 0);
		case 1: return (DMP2_OPEN_LIM != 0);
		case 2: return (DMP3_OPEN_LIM != 0);
		default: return false;
	}
}

static bool Damper_Close_Limit(uint8_t ch)
{
	switch(ch)
	{
		case 0: return (DMP1_CLOSE_LIM != 0);
		case 1: return (DMP2_CLOSE_LIM != 0);
		case 2: return (DMP3_CLOSE_LIM != 0);
		default: return false;
	}
}

static void Damper_Process(uint8_t ch)
{
	Damper_Ctrl_t *d;
	bool want_open;
	bool open_lim;
	bool close_lim;
	uint8_t want_dir;

	if(ch >= MAX_PID_CHANNEL) return;

	// 该层未上电或掉电/烟感故障锁存中：降温口继电器全部关停，避免无电触发30s超时锁死
	if(!Layer_Powered(ch) || Power_Fault_Stop[ch])
	{
		Damper_Force_Stop(ch);
		return;
	}

	d = &Damper[ch];
	want_open  = ChannelConfig[ch].Superheat;
	open_lim   = Damper_Open_Limit(ch);
	close_lim  = Damper_Close_Limit(ch);
	want_dir   = want_open ? 1 : 2;

	// 开/关限位同时有效：接线或机械异常，立即停止输出，不再动作
	if(open_lim && close_lim)
	{
		Damper_Set_Out(ch, 0, 0);
		d->state = 0;
		return;
	}
	
	// 动作中
	if(d->state != 0)
	{
		if((uwTick - d->start_tick) > DAMPER_TRAVEL_TIMEOUT)   // 超时没到位
		{
			Damper_Set_Out(ch, 0, 0);
			d->last_dir  = d->state;
			d->state     = 0;
			d->fault     = 1;
			d->stop_tick = uwTick;
			return;
		}

		if(d->state == 1)
		{
			if(open_lim)
			{
				Damper_Set_Out(ch, 0, 0);
				d->state = 0; d->fault = 0; d->last_dir = 1; d->stop_tick = uwTick;
			}
		}
		else
		{
			if(close_lim)
			{
				Damper_Set_Out(ch, 0, 0);
				d->state = 0; d->fault = 0; d->last_dir = 2; d->stop_tick = uwTick;
			}
		}
		return;
	}

	// 空闲：已经在目标位置
	if((want_dir == 1) && open_lim)  return;
	if((want_dir == 2) && close_lim) return;

	// 超时故障锁存：同方向不再重试
	if(d->fault && (d->last_dir == want_dir)) return;

	// 换向间隔
	if((d->last_dir != 0) && (d->last_dir != want_dir) &&
	   ((uwTick - d->stop_tick) < DAMPER_REVERSE_DELAY)) return;

	if(want_dir == 1) Damper_Set_Out(ch, 1, 0);
	else              Damper_Set_Out(ch, 0, 1);

	d->state      = want_dir;
	d->start_tick = uwTick;
	d->fault      = 0;
}

/* ====================== 新增逻辑：加热过载 / 超温停止 ====================== */
static bool Heat_OL_Input(uint8_t ch)
{
	switch(ch)
	{
		case 0: return (HEAT1_OL != 0);
		case 1: return (HEAT2_OL != 0);
		case 2: return (HEAT3_OL != 0);
		default: return false;
	}
}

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

	if(Heat_OL_Input(ch))          // 加热过载：只停加热，风机继续
	{
		switch(ch)
		{
			case 0: SYS_Status = SYS_HEAT1_ERR; break;
			case 1: SYS_Status = SYS_HEAT2_ERR; break;
			case 2: SYS_Status = SYS_HEAT3_ERR; break;
			default: break;
		}
		stop = true;
	}
	else if(PID_EN[ch])            // 超温：实测温度 >= 设定 + HEAT_OT_MARGIN_C
	{
		float t = Heat_Layer_Temp(ch);
		if((t >= 0.0f) && (t >= (SetPoint[ch] + HEAT_OT_MARGIN_C)))
		{
			stop = true;
		}
	}

	Heat_Stop[ch] = stop;

	switch(ch)
	{
		case 0: HEAT1_OT_STOP = stop; break;
		case 1: HEAT2_OT_STOP = stop; break;
		case 2: HEAT3_OT_STOP = stop; break;
		default: break;
	}
}

/* ===== 新增逻辑：排风散热 = 排风机 + 降温口时序（3 层版） ===== */
/***********************************************************************************************
 * 名    称: Radiating()
 * 功    能: 排风散热
 * 入口参数: 无	
 * 出口参数: 无
*  控    制:Y06/Y07/Y10 排风机 + 降温口，随超温状态动作
***********************************************************************************************/

void Radiating()
{
	uint8_t ch;

	for(ch = 0; ch < MAX_PID_CHANNEL; ch++)
	{
		bool superheat = ChannelConfig[ch].Superheat && Layer_Powered(ch) && !Power_Fault_Stop[ch];

		// 排风机：超温排风时开
		switch(ch)
		{
			case 0: Y06 = superheat ? 1 : 0; break;   //1层排风机
			case 1: Y07 = superheat ? 1 : 0; break;   //2层排风机
			case 2: Y10 = superheat ? 1 : 0; break;   //3层排风机
			default: break;
		}

		// 降温口：超温时开、恢复后关（带限位与时序保护）
		Damper_Process(ch);
	}

	// 负载区排风
	if(Temp_Array[0] > PF_Temp*100 + 400)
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

// 抽离：PID_EN 转换为 Area_State（仅维护这一处即可）
// PID_EN 转换为 Area_State
static inline void PID_EN_To_Area_State(uint8_t ch)
{
    if(ch >= MAX_PID_CHANNEL) return;     //
    __disable_irq();
    if(PID_EN[ch])
    {
        Area_State_Array[ch] = AREA_RUN;
    }
    else
    {
        Area_State_Array[ch] = AREA_STOP;
    }
    __enable_irq();
}

// 宏定义：判断是否为“可操作状态”
#define IS_OPERABLE_STATE(ch) ( Area_State_Array[ch] != AREA_WAIT )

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

/* ===== 新增逻辑：是否已降到"降温目标温度"（降到才允许开门） ===== */
bool Cool_Done(uint8_t ch)
{
	uint8_t idx;
	float t;

	if(ch >= MAX_PID_CHANNEL) return true;

	idx = PidCh[ch].PT100_Chan;
	if(idx >= PT100_MAX_CHANNEL) return true;          // 没温度数据时不锁门
	t = (float)TempValue_Avg[idx] / 100.0f;
	return (t <= CoolPoint[ch]);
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

/* ===== 新增逻辑：关门状态变化检测（X07/X10/X11） ===== */
/* 本次发生变化的层号和状态（给上报用） */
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

	if(X07) door_now |= 0x01;
	if(X10) door_now |= 0x02;
	if(X11) door_now |= 0x04;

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
    key_operated = false; // 重置全局按键操作标记
    
    for(ch = 0; ch < MAX_PID_CHANNEL; ch++)   //
    {
        // 1. 读取当前通道的最新状态（实时读取，不提前缓存）
        __disable_irq();
        Area_State_E cur_state = Area_State_Array[ch];
        bool pid_en = PID_EN[ch];
        __enable_irq();

        // 2. 启动按钮处理：短按设置RUN + 上锁
        bool start_pressed = Key_Debounce(START_BTN_PORT(ch), START_BTN_PIN(ch));
        Report_Start_Edge(ch, start_pressed);   // 新增逻辑：启动键按下瞬间上报一次
        if(start_pressed)
        {
            __disable_irq();
//            if(Area_State_Array[ch] != AREA_FORCE_UNLOCK)
//            {
//                Area_State_Array[ch] = AREA_RUN;
//                cur_state = AREA_RUN; // 同步更新当前状态
//                Set_Manual_Op_Lock(ch);
//                key_operated = true;
//            }
					  Area_State_Array[ch] = AREA_RUN;
            cur_state = AREA_RUN; 
            Set_Manual_Op_Lock(ch);
            key_operated = true;
            __enable_irq();
        }

        // 3. 停止按钮：消抖 + 状态更新
        bool stop_key_pressed = Key_Debounce(STOP_BTN_PORT(ch), STOP_BTN_PIN(ch));
        if(stop_key_pressed != Stop_Key_State[ch])
        {
            Stop_Key_State[ch] = stop_key_pressed;
            if(stop_key_pressed)
            {
                Report_Button_Change(ch, 2);        // 新增逻辑：停止键按下上报
                // 首次按下：初始化时间戳
                Stop_Key_Press_Time[ch] = uwTick;
                is_stop_long_pressing[ch] = false; // 重置长按标记
            }
            else
            {
//                // 按键释放：处理短按逻辑
//                uint32_t press_duration = uwTick - Stop_Key_Press_Time[ch];
//                if(press_duration > 0 && press_duration < LONG_PRESS_TIME)
//                {
//                    __disable_irq();
//                    if(Area_State_Array[ch] != AREA_FORCE_UNLOCK)
//                    {
//                        Area_State_Array[ch] = AREA_STOP;
//                        cur_state = AREA_STOP; // 同步更新
//                        Set_Manual_Op_Lock(ch);
//                        key_operated = true;
//                    }
//                    __enable_irq();
//                }
                // 释放后重置状态
                Stop_Key_Press_Time[ch] = 0;
                is_stop_long_pressing[ch] = false;
            }
        }

        // 4. 停止按钮长按处理：切换强制解锁/解除
        if(Stop_Key_State[ch] && Stop_Key_Press_Time[ch] > 0)
        {
//            uint32_t press_elapsed = uwTick - Stop_Key_Press_Time[ch];
//            if(press_elapsed < LONG_PRESS_TIME)
//            {
//                is_stop_long_pressing[ch] = true; // 长按中
//            }
//            else if(press_elapsed >= LONG_PRESS_TIME)
//            {
//                __disable_irq();
//                if(cur_state != AREA_WAIT)
//                {
//                    if(cur_state == AREA_FORCE_UNLOCK)
//                    {
//                        // 解除强制解锁
//                        PID_EN_To_Area_State(ch);
//                        cur_state = Area_State_Array[ch]; // 同步最新状态
//                        Clear_Manual_Op_Lock(ch);
//                    }
//                    else
//                    {
//                        // 进入强制解锁
//                        Area_State_Array[ch] = AREA_FORCE_UNLOCK;
//                        cur_state = AREA_FORCE_UNLOCK;
//                        Set_Manual_Op_Lock(ch);
//                    }
//                    key_operated = true;
//                }
//                __enable_irq();
//                // 重置时间戳，避免重复触发
//                Stop_Key_Press_Time[ch] = 0;
//                is_stop_long_pressing[ch] = false;
//            }
							uint32_t press_elapsed = uwTick - Stop_Key_Press_Time[ch];
								if(press_elapsed >= LONG_PRESS_TIME)
								{
										__disable_irq();
										// 长按停止键：直接设置为停止状态 + 上锁
										Area_State_Array[ch] = AREA_STOP;
										cur_state = AREA_STOP;
										Set_Manual_Op_Lock(ch);
										key_operated = true;
										__enable_irq();
										// 重置时间戳，避免重复触发
										Stop_Key_Press_Time[ch] = 0;
										is_stop_long_pressing[ch] = false;
								}
								else
								{
										// 长按中标记
										is_stop_long_pressing[ch] = true;
								}
        }

        // 5. 实时同步逻辑：手动上锁时跳过同步
        __disable_irq();
        bool manual_lock = manual_op_lock[ch];
        __enable_irq();
        
        if(!is_stop_long_pressing[ch] && IS_OPERABLE_STATE(ch) && !key_operated && !manual_lock)
        {
            PID_EN_To_Area_State(ch);
            // 同步更新状态
            __disable_irq();
            cur_state = Area_State_Array[ch];
            pid_en = PID_EN[ch];
            __enable_irq();
        }

        // 6. 指示灯逻辑（简化+使用最新cur_state/pid_en）
//        if(cur_state == AREA_FORCE_UNLOCK)
//        {
//            Set_One_IO_OUT(START_LED_PIN(ch), 1);
//            Set_One_IO_OUT(STOP_LED_PIN(ch), 1);
//        }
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
        else if(cur_state == AREA_STOP)
        {
            Set_One_IO_OUT(START_LED_PIN(ch), 0);
            Set_One_IO_OUT(STOP_LED_PIN(ch), 1);
        }

        // 7. 电磁门逻辑（使用最新状态）
        __disable_irq();
        bool long_pressing = is_stop_long_pressing[ch];
        __enable_irq();
        
//        if(cur_state == AREA_FORCE_UNLOCK || long_pressing || cur_state == AREA_WAIT)
//        {
//            Set_One_IO_OUT(LOCK_PIN(ch), 0); // 解锁
//        }
//        else
//        {
//            Set_One_IO_OUT(LOCK_PIN(ch), pid_en ? 1 : 0); // 正常控制
//        }
				 if(long_pressing || cur_state == AREA_WAIT || !Layer_Powered(ch) || Power_Fault_Stop[ch])
        {
            Set_One_IO_OUT(LOCK_PIN(ch), 0); // 解锁（长按停止/空闲/急停断电/掉电故障均允许开门）
        }
        else
        {
            // 新增逻辑：加热中上锁；停用后未降到"降温目标温度"仍保持上锁，降到才解锁
            Set_One_IO_OUT(LOCK_PIN(ch), (pid_en || !Cool_Done(ch)) ? 1 : 0);
        }
    }

    Door_State_Check();   // 新增逻辑：关门状态变化检测
    Report_Process();     // 新增逻辑：发送 / 重发上报帧
}
