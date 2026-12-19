#include "PID.h" 

/* 本文件中标注“新增逻辑”的段落，是“掌锐离线老化柜上3层”改造新增/改写的逻辑 */

// 三通道独立PID实例
PID_HandleTypeDef PidCh[MAX_PID_CHANNEL] = {0};
// 三通道独立目标温度（默认27℃）
float SetPoint[MAX_PID_CHANNEL] = {27.0f, 27.0f, 27.0f}; // 新增逻辑：三通道独立目标温度
uint8_t PID_MAX = 100;

/***********************************************************************************************
 * 名    称: pid_pro()
 * 功    能: PID算法处理（单通道独立计算）
 * 入口参数: Pid-当前通道PID实例，NowPoint-当前温度
 * 出口参数: PID输出值（0~100）
***********************************************************************************************/
int8_t pid_pro(PID_HandleTypeDef* Pid, float NowPoint)
{
    float Data = 0.0f;
    int8_t temp_pid = 0;
    uint8_t ch_idx = 0; // 通道索引

    // 1. 空指针保护 + 通道索引合法性检查
    if (Pid == NULL || Pid < PidCh || Pid >= PidCh + MAX_PID_CHANNEL) {
        #if PID_Debug
        printf("PID Error: Invalid Pid pointer\r\n");
        #endif
        return 0; // 非法指针/通道，返回0
    }
    ch_idx = (uint8_t)(Pid - PidCh); // 计算当前通道索引

    // 2. 计算当前误差（目标温度 - 当前温度）
    Pid->NowError = SetPoint[ch_idx] - NowPoint;  

    #if PID_Debug
    printf("CH%d: Set=%.1f, Now=%.1f, Err=%.1f, MaxErr=%.1f\r\n",
           ch_idx, SetPoint[ch_idx], NowPoint, Pid->NowError, Pid->MaxError);
    #endif

    // 3. 优先处理大误差场景：误差远大于阈值，强制满功率输出（核心修复）
    if(Pid->NowError >= Pid->MaxError) 
    {
        temp_pid = PID_MAX; // 误差过大，直接满功率
        #if PID_Debug
        printf("CH%d: Big error, output MAX(%d)\r\n", ch_idx, PID_MAX);
        #endif
    }
    // 4. 误差在有效范围，执行PID精细调节
    else if(Pid->NowError > PID_ERROR_LOWER_LIMIT)
    {
        // 3.1 积分累加（带限幅，防止积分饱和）
        Pid->SumError += Pid->NowError;
        Pid->SumError = (Pid->SumError > Pid->Max_Integral) ? Pid->Max_Integral : Pid->SumError;
        Pid->SumError = (Pid->SumError < -Pid->Max_Integral) ? -Pid->Max_Integral : Pid->SumError;
        
        // 3.2 微分计算（标准PID一阶微分）
        Pid->dError = Pid->NowError - Pid->LastError;
        
        // 3.3 PID核心公式计算
        Data = (Pid->Proportion * Pid->NowError) + 
               (Pid->Integral * Pid->SumError) + 
               (Pid->Derivative * Pid->dError);
        
        // 3.4 输出限幅
        Data = (Data > PID_MAX) ? PID_MAX : Data;
        Data = (Data < PID_MIN_OUTPUT) ? PID_MIN_OUTPUT : Data;
        temp_pid = (int8_t)Data;

        #if PID_Debug
        printf("CH%d-PID: P=%.2f, I=%.2f, D=%.2f, Out=%d\r\n", 
               ch_idx,
               Pid->Proportion * Pid->NowError,
               Pid->Integral * Pid->SumError,
               Pid->Derivative * Pid->dError,
               temp_pid);
        #endif
    }
    else // 误差过小/为负（当前温度 >= 目标温度）：停止加热
    {
        temp_pid = PID_MIN_OUTPUT;
        #if PID_Debug
        printf("CH%d: Temp too high, output MIN(%d)\r\n", ch_idx, PID_MIN_OUTPUT);
        #endif
    }

    // 4. 更新误差历史（保证下次微分计算准确）
    Pid->PrevError = Pid->LastError;
    Pid->LastError = Pid->NowError;

    return temp_pid;
}
