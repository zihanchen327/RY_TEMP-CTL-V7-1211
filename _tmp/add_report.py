# -*- coding: utf-8 -*-
"""新增：按键状态 / 关门状态变化时主动上报（最多 3 次，收到应答即停）"""
import os

BASE = 'APP V6'
APP_H = os.path.join(BASE, r'HARDWARE\inc\APP.h')
APP_C = os.path.join(BASE, r'HARDWARE\src\APP.c')
IO_C = os.path.join(BASE, r'HARDWARE\src\IO.c')


def load(p):
    return open(p, 'rb').read().decode('gb18030').replace('\r\n', '\n')


def save(p, t):
    open(p, 'wb').write(t.replace('\n', '\r\n').encode('gb18030'))


def rep(t, old, new, count=1, tag=''):
    got = t.count(old)
    assert got == count, f'{tag or old[:40]}: 期望 {count} 处，实际 {got} 处'
    return t.replace(old, new)


# =====================================================================
# APP.h
# =====================================================================
t = load(APP_H)
t = rep(t, '#define IAP_Reset', '''// ---------- 新增逻辑：主动上报 ----------
#define CMD_UP_BTN_STATE      0xF0    // 按键状态变化上报：AB 08 F0 | ch | 按键值 | 校验
#define CMD_UP_DOOR_STATE     0xF1    // 关门状态变化上报：AB 08 F1 | S1 | S2 | S3 | 校验
#define UP_REPORT_MAX         3       // 同一次变化最多上报几次
#define UP_REPORT_GAP         100     // 两次上报之间的最小间隔（ms）
#define UP_BUS_IDLE_MIN       20      // 最近多少 ms 没收到上位机数据才允许上报（ms）
''' + '#define IAP_Reset', tag='IAP_Reset')
t = rep(t, 'void TempBoard_UART_Receiver(void);', '''void TempBoard_UART_Receiver(void);

// ---------- 新增逻辑：主动上报接口 ----------
void Report_Button_Change(uint8_t ch, uint8_t btn_val);   // 按键状态变化 -> 排队上报
void Report_Door_Change(void);                            // 关门状态变化 -> 排队上报
void Report_Process(void);                                // 主循环调用：发送/重发
void Report_Ack(void);                                    // 上位机应答 -> 停止重发
bool Report_Start_Edge(uint8_t ch, bool pressed);         // 启动键上升沿检测''', tag='TempBoard_UART_Receiver')
save(APP_H, t)

# =====================================================================
# APP.c
# =====================================================================
t = load(APP_C)

t = rep(t, 'uint8_t Heartbeat_Pack = 4;', '''uint8_t Heartbeat_Pack = 4;''', tag='Heartbeat')

# 上报状态变量插到 Heartbeat_Pack 定义之后
t = rep(t, 'uint8_t PF_Temp = 40;', '''uint8_t PF_Temp = 40;''', tag='PF_Temp')

anchor = '// -------------------------- 全局变量 --------------------------'
assert t.count(anchor) == 1, '全局变量标题未找到'
t = t.replace(anchor, '''// ---------- 新增逻辑：主动上报状态 ----------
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
static volatile uint32_t PC_Last_Rx_Tick = 0;   // 最近一次收到上位机字节的时间

''' + anchor, 1)

# 记录上位机最近收字节时间
t = rep(t, '''		Data = (uint8_t)huart3.Instance->DR;
		if(SYS_UART_TimeOut == 0)''', '''		Data = (uint8_t)huart3.Instance->DR;
		PC_Last_Rx_Tick = uwTick;               // 新增逻辑：记录最近收到上位机数据的时间
		if(SYS_UART_TimeOut == 0)''', tag='System_UART_Receiver')

# 合法帧到达即视为应答
t = rep(t, '''							RX_Receive_State = 1;
							UART_RxIndx = 0;
							Heartbeat_Pack = 4;''', '''							RX_Receive_State = 1;
							UART_RxIndx = 0;
							Heartbeat_Pack = 4;
							Report_Ack();               // 新增逻辑：上位机应答，停止重发''', tag='ACK')

# 上报实现
anchor2 = '''//向上位机透传数据
void PC485_Send(uint8_t* Data,uint8_t Len)'''
assert t.count(anchor2) == 1, 'PC485_Send 注释未找到'
REPORT_IMPL = '''/* ==================== 新增逻辑：按键 / 关门状态主动上报 ====================
   规则：检测到状态变化 -> 排一帧上报；上位机应答后立即停止；
         没应答则每 100ms 重发一次，最多发 3 次；
         只在总线空闲（最近 20ms 没收到上位机数据）时发送，避免 485 撞车。 */
static void Report_Send(uint8_t type, const uint8_t *data, uint8_t len)
{
	uint8_t tx[8];
	uint8_t i, sum = 0;

	tx[0] = 0xAB;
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

static void Report_Queue(uint8_t type, const uint8_t *data, uint8_t len)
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
	uint8_t d[3];
	d[0] = ch;
	d[1] = btn_val;
	Report_Queue(CMD_UP_BTN_STATE, d, 2);
}

void Report_Door_Change(void)
{
	uint8_t d[3];
	d[0] = (X07 != 0) ? 1 : 0;        //1层关门限位
	d[1] = (X10 != 0) ? 1 : 0;        //2层
	d[2] = (X11 != 0) ? 1 : 0;        //3层
	Report_Queue(CMD_UP_DOOR_STATE, d, 3);
}

void Report_Ack(void)
{
	if(Report_Task.type != 0)
	{
		Report_Task.acked = 1;
		Report_Task.type  = 0;        // 已确认，结束任务
	}
}

void Report_Process(void)
{
	uint32_t now = uwTick;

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
}

'''
t = t.replace(anchor2, REPORT_IMPL + anchor2, 1)
save(APP_C, t)

# =====================================================================
# IO.c
# =====================================================================
t = load(IO_C)

# 启动键：边沿检测上报
t = rep(t, '''        // 2. 启动按钮处理：短按设置RUN + 上锁
        if(Key_Debounce(START_BTN_PORT(ch), START_BTN_PIN(ch)))''', '''        // 2. 启动按钮处理：短按设置RUN + 上锁
        bool start_pressed = Key_Debounce(START_BTN_PORT(ch), START_BTN_PIN(ch));
        Report_Start_Edge(ch, start_pressed);   // 新增逻辑：启动键按下瞬间上报一次
        if(start_pressed)''', tag='启动键')

# 停止键：按下时上报
t = rep(t, '''            if(stop_key_pressed)
            {
                // 首次按下：初始化时间戳''', '''            if(stop_key_pressed)
            {
                Report_Button_Change(ch, 2);        // 新增逻辑：停止键按下上报
                // 首次按下：初始化时间戳''', tag='停止键')

# 辅助函数（边沿检测 + 关门检测）
anchor3 = '''// 区域按钮处理
void Area_Button_Process(void)'''
assert t.count(anchor3) == 1, 'Area_Button_Process 注释未找到'
HELPERS = '''/* ===== 新增逻辑：启动键按下瞬间只上报一次（检测上升沿） ===== */
bool Report_Start_Edge(uint8_t ch, bool pressed)
{
	static bool last[MAX_PID_CHANNEL] = {false, false, false};

	if(ch >= MAX_PID_CHANNEL) return false;
	if(pressed && !last[ch])
	{
		last[ch] = true;
		Report_Button_Change(ch, 1);            // 1=启动键
		return true;
	}
	if(!pressed) last[ch] = false;
	return false;
}

/* ===== 新增逻辑：关门状态变化检测（X07/X10/X11） ===== */
static void Door_State_Check(void)
{
	static uint8_t last_door = 0xFF;           // 0xFF = 还没读过
	uint8_t door_now = 0;

	if(X07) door_now |= 0x01;
	if(X10) door_now |= 0x02;
	if(X11) door_now |= 0x04;

	if(door_now != last_door)
	{
		last_door = door_now;
		Report_Door_Change();
	}
}

'''
t = t.replace(anchor3, HELPERS + anchor3, 1)

# 结束循环后处理上报
t = rep(t, '''        else
        {
            Set_One_IO_OUT(LOCK_PIN(ch), pid_en ? 1 : 0); // 正常控制
        }
    }
}''', '''        else
        {
            Set_One_IO_OUT(LOCK_PIN(ch), pid_en ? 1 : 0); // 正常控制
        }
    }

    Door_State_Check();   // 新增逻辑：关门状态变化检测
    Report_Process();     // 新增逻辑：发送 / 重发上报帧
}''', tag='Area_Button_Process 结尾')
save(IO_C, t)

# =====================================================================
# 校验
# =====================================================================
for p in (APP_H, APP_C, IO_C):
    raw = open(p, 'rb').read()
    raw.decode('gb18030')
    body = raw.decode('gb18030').replace('\r\n', '\n')
    assert body.count('{') == body.count('}'), f'{p} 括号不平衡'
    assert raw.count(b'\r\n') == raw.count(b'\n'), f'{p} 行尾异常'
    print('ok', p, len(raw))
print('REPORT PATCH OK')
