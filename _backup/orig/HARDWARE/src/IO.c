#include "IO.h"


// 手动操作锁（新增4通道）
static bool manual_op_lock[4] ={false, false, false, false}; // 初始为false，无手动操作
static bool is_stop_long_pressing[4] = {false, false, false, false}; // 长按中标记（新增4通道）
static bool key_operated = false; // 全局按键操作标记（可选：按需求调整）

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
	switch(Chanle)
	{
		case 0:		Y00 = (EN != 0);	break;
		case 1:		Y01 = ((EN != 0)&&(X07));	break;			//门关紧后才能上锁
		case 2:		Y02 = (EN != 0);	break;
		case 3:		Y03 = ((EN != 0)&&(X10));	break;			//门关紧后才能上锁
		case 4:		Y04 = (EN != 0);	break;
		case 5:		Y05 = ((EN != 0)&&(X11));	break;			//门关紧后才能上锁
		case 6:		Y06 = (EN != 0);	break;
		case 7:		Y07 = (EN != 0);	break;
		case 8:		Y10 = (EN != 0);	break;
		case 9:		Y11 = (EN != 0);	break;	
		case 10:	Y12 = (EN != 0);	break;	
		case 11:	Y13 = (EN != 0);	break;	
		case 12:	Y14 = (EN != 0);	break;	
		case 13:	Y15 = (EN != 0);	break;	
		case 14:	Y16 = (EN != 0);	break;	
		case 15:	Y17 = (EN != 0);	break;
		case 16:	Y20 = (EN != 0);	break;
		case 17:	Y21 = (EN != 0);	break;		
		case 18:	Y22 = (EN != 0);	break;		
		case 19:	Y23 = (EN != 0);	break;
//		case 20:	Y24 = (EN != 0);	break;
//		case 21:	Y25 = (EN != 0);	break;		
//		case 22:	Y26 = (EN != 0);	break;		
//		case 23:	Y27 = (EN != 0);	break;		
		
		//新增
		case 24:	Y30 = (EN != 0);	break;	
		case 25:	Y31 = (EN != 0);	break;
		case 26:	Y32 = (EN != 0);	break;
		case 27:	Y33 = (EN != 0);	break;	
		case 28:	Y34 = (EN != 0);	break;	
		case 29:	Y35 = ((EN != 0)&&(X22));	break;			//门关紧后才能上锁
		case 30:	Y36 = (EN != 0);	break;	
		case 31:	Y37 = (EN != 0);	break;	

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

void Get_In_IO(uint8_t* Data)
{
	uint8_t Status = 0;
	Status = X27<<7;	//X27 预留   （新增 X20-X27 新增4通道）
	Status += X26<<6;	//X26 预留
	Status += X25<<5;	//X25 预留
	Status += X24<<4;	//X24 4层已上电
	Status += X23<<3;	//X23 4层热风机过载
	Status += X22<<2;	//X22 4层关门限位
	Status += X21<<1;	//X21 4层停止
	Status += X20;		//X20 4层启动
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
	Status += X00;		//X00 急停
	*Data = Status;	
}

/***********************************************************************************************
 * 名    称: Signal_Dispose()
 * 功    能: 信号处理
 * 入口参数: 无	
 * 出口参数: 无
***********************************************************************************************/

void Signal_Dispose()
{
    // 修改：改为4个通道的独立状态记录

    static bool pid_last_status[4] = {false, false, false,false};
    uint8_t ch = 0; // 通道遍历变量

    // -------------------------- 1. PID使能状态变化检测（核心保护） --------------------------
    for(ch = 0; ch < 4; ch++)       //（ch < 4 新增4通道）
    {
        if(PID_EN[ch] != pid_last_status[ch])
        {
            __disable_irq(); // 临界区保护
            pid_last_status[ch] = PID_EN[ch];
            __enable_irq();

            if(PID_EN[ch] == true)
            {
                SYS_Status = SYS_OK; // 有通道使能则系统状态正常
                switch(ch)
                {
                    case 0: Y00 = 1; break;				//老化开始即打开循环风机
                    case 1: Y02 = 1; break;				//老化开始即打开循环风机
                    case 2: Y04 = 1; break;				//老化开始即打开循环风机
                    case 3: Y36 = 1; break;				//老化开始即打开循环风机（Y36对应四层循环风机 新增4通道）
																		
                }                
            }
            else
            {
                // 该通道失能→释放对应安全门+清零超温标记+关闭对应风机
//                ChannelConfig[ch].Superheat = false;
                Set_SafeOut(ChannelConfig[ch].SafeOut, false);
                // 关闭对应风机（Y00=通道0，Y02=通道1，Y04=通道2，Y06=通道3）
                switch(ch)
                {
                    case 0: Y00 = 0; break;				//老化结束即关闭循环风机
                    case 1: Y02 = 0; break;				//老化结束即关闭循环风机
                    case 2: Y04 = 0; break;				//老化结束即关闭循环风机
                    case 3: Y36 = 0; break;				//老化开始即打开循环风机（Y36对应四层循环风机 新增4通道）								
                }
            }
        }
    }

    // -------------------------- 2. 4个风机过载保护（适配接线图X11-X14） --------------------------
    // 2.1 1风机过载（X12高电平有效，接线图对应1风机过载）
    if(X12)
    {
        SYS_Status = SYS_FAN1_ERR; // 1风机过载错误码
        __disable_irq();
				ch = 0;
//         for(ch = 0; ch < 3; ch++) 
					PID_EN[ch] = false;// 修改：关闭所有通道的PID_EN
        __enable_irq();

        // 故障保护：全关风机+释放所有安全门+清零超温标记
//        for(ch = 0; ch < 3; ch++)
//        {
            ChannelConfig[ch].Superheat = false;
            Set_SafeOut(ChannelConfig[ch].SafeOut, false);
//        }
//        Y00 = Y02 = Y04 = 0;
        Y00 = 0;
			
        return; // 故障处理完成，避免后续逻辑干扰
    }

    // 2.2 2风机过载（X13高电平有效，接线图对应2风机过载）
    if(X13)
    {
        SYS_Status = SYS_FAN2_ERR; // 2风机过载错误码
        __disable_irq();
				ch = 1;
//        for(ch = 0; ch < 3; ch++) 
					PID_EN[ch] = false;
        __enable_irq();

//        for(ch = 0; ch < 3; ch++)
//        {
            ChannelConfig[ch].Superheat = false;
            Set_SafeOut(ChannelConfig[ch].SafeOut, false);
//        }
//        Y00 = Y02 = Y04 = 0;
        Y02 = 0;
			
        return;
    }

    // 2.3 3风机过载（X14高电平有效，接线图对应3风机过载）
    if(X14)
    {
        SYS_Status = SYS_FAN3_ERR; // 3风机过载错误码
        __disable_irq();
				ch = 2;
//        for(ch = 0; ch < 3; ch++) 
					PID_EN[ch] = false;
        __enable_irq();

//        for(ch = 0; ch < 3; ch++)
//        {
            ChannelConfig[ch].Superheat = false;
            Set_SafeOut(ChannelConfig[ch].SafeOut, false);
//        }
//        Y00 = Y02 = Y04 = 0;
			Y04 = 0;
        return;
    }

    // 2.4 4风机过载（X23高电平有效，接线图对应4风机过载）（X23对应风机过载 新增4通道）
    if(X23)
    {
        SYS_Status = SYS_FAN4_ERR; // 4风机过载错误码
        __disable_irq();
				ch = 3;
//        for(ch = 0; ch < 4; ch++) 
			  PID_EN[ch] = false;
        __enable_irq();

//        for(ch = 0; ch < 4; ch++)
//        {
            ChannelConfig[ch].Superheat = false;
            Set_SafeOut(ChannelConfig[ch].SafeOut, false);
//       }
//        Y00 = Y02 = Y04 = Y06 = 0;
        return;
    }
		
		
//		 if((!X15)&&(PID_Early[0] == 0))		//已经启动且1层烟感异常  烟感正常常闭
//		 {
//			 HAL_Delay(5);
//			 if(!X15)
//			 {
//				SYS_Status = SYS_SMOKE1_ERR;
//				ch = 0;
//				PID_EN[ch] = false;
//        ChannelConfig[ch].Superheat = false;
//        Set_SafeOut(ChannelConfig[ch].SafeOut, false);
//			 Y00 = 0;//关一层热风机
//			 return;
//			 }
//		 }
//		 if((!X16)&&(PID_Early[1] == 0))		//已经启动且2层烟感异常
//		 {
//			 HAL_Delay(5);
//			 if(!X16)
//			 {			 
//				SYS_Status = SYS_SMOKE2_ERR;
//				ch = 1;
//				PID_EN[ch] = false;
//        ChannelConfig[ch].Superheat = false;
//        Set_SafeOut(ChannelConfig[ch].SafeOut, false);
//			 Y02 = 0;//关二层热风机
//			 return;
//			 }
//		 }		
//		 if((!X17)&&(PID_Early[2] == 0))		//已经启动且3层烟感异常
//		 {
//			 HAL_Delay(5);
//			 if(!X17)
//			 {			 
//				SYS_Status = SYS_SMOKE3_ERR;
//				ch = 2;
//				PID_EN[ch] = false;
//        ChannelConfig[ch].Superheat = false;
//        Set_SafeOut(ChannelConfig[ch].SafeOut, false);
//			 Y04 = 0;//关三层热风机
//			 return;
//			 }
//		 }	
//		 
//		 if((!X24)&&(PID_Early[3] == 0))		//已经启动且4层烟感异常 （新增4通道）
//		 {
//			 HAL_Delay(5);
//			 if(!X24)
//			 {			 
//				SYS_Status = SYS_SMOKE4_ERR;
//				ch = 3;
//				PID_EN[ch] = false;
//        ChannelConfig[ch].Superheat = false;
//        Set_SafeOut(ChannelConfig[ch].SafeOut, false);
//			 Y36 = 0; //关四层热风机
//			 return;
//			 }
//		 }	



		 
}

/***********************************************************************************************
 * 名    称: Radiating()
 * 功    能: 排风散热
 * 入口参数: 无	
 * 出口参数: 无
*  控    制:Y01风阀启动，Y02风阀关闭，
***********************************************************************************************/

void Radiating()
{
	  // 通道0：Superheat=true → 开启，否则关闭
    Y06 = ChannelConfig[0].Superheat ? 1 : 0;  //一层排风机
    Y30 = ChannelConfig[0].Superheat ? 1 : 0;  //一层风阀
    // 通道1：Superheat=true → 开启，否则关闭
    Y07 = ChannelConfig[1].Superheat ? 1 : 0;  //二层排风机
    Y31 = ChannelConfig[1].Superheat ? 1 : 0;  //二层风阀
    // 通道2：Superheat=true → 开启，否则关闭
    Y10 = ChannelConfig[2].Superheat ? 1 : 0;  //三层排风机
    Y32 = ChannelConfig[2].Superheat ? 1 : 0;  //三层风阀
    // 通道3：Superheat=true → 开启，否则关闭
    Y37 = ChannelConfig[3].Superheat ? 1 : 0;  //四层排风机 （新增4通道）
	  Y33 = ChannelConfig[3].Superheat ? 1 : 0;	 //四层风阀   （新增4通道）
	
	
		if(Temp_Array[0] > PF_Temp*100 + 400)
			Y17 = 1;                                //负载区排风 （新增 修改负载区排风引脚）
		else	if(Temp_Array[0] < PF_Temp*100 - 400)
			Y17 = 0;                                //负载区排风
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

// 手动操作锁（4个通道，标记是否由按键手动设置状态）

// 清除指定通道的手动操作锁
void Clear_Manual_Op_Lock(uint8_t ch)
{
    // 校验通道合法性，避免数组越界    
    if(ch >= 4) return;      //（新增4通道）
    
    __disable_irq(); // 临界区保护
    manual_op_lock[ch] = false;
    __enable_irq();
}

// 可选：设置指定通道的手动操作锁（如果其他文件需要上锁）
void Set_Manual_Op_Lock(uint8_t ch)
{
    if(ch >= 4) return;     //（新增4通道）
    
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
    if(ch < 4)            //（新增4通道）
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
    if(ch >= 4) return;     //（新增4通道）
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

// 区域按钮处理
void Area_Button_Process(void)
{
    uint8_t ch;
    key_operated = false; // 重置全局按键操作标记
    
    for(ch = 0; ch < 4; ch++)   //（新增4通道）
    {
        // 1. 读取当前通道的最新状态（实时读取，不提前缓存）
        __disable_irq();
        Area_State_E cur_state = Area_State_Array[ch];
        bool pid_en = PID_EN[ch];
        __enable_irq();

        // 2. 启动按钮处理：短按设置RUN + 上锁
        if(Key_Debounce(START_BTN_PORT(ch), START_BTN_PIN(ch)))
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
				 if(long_pressing || cur_state == AREA_WAIT)
        {
            Set_One_IO_OUT(LOCK_PIN(ch), 0); // 解锁
        }
        else
        {
            Set_One_IO_OUT(LOCK_PIN(ch), pid_en ? 1 : 0); // 正常控制
        }
    }
}
