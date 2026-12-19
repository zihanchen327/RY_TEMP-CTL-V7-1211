# -*- coding: utf-8 -*-
"""上报协议重做：ACK 专用帧 + 序号 + 1000ms 重发"""
import os

BASE = 'APP V6'
APP_H = os.path.join(BASE, r'HARDWARE\inc\APP.h')
APP_C = os.path.join(BASE, r'HARDWARE\src\APP.c')


def load(p):
    return open(p, 'rb').read().decode('gb18030').replace('\r\n', '\n')


def save(p, t):
    open(p, 'wb').write(t.replace('\n', '\r\n').encode('gb18030'))


# =====================================================================
# APP.h
# =====================================================================
t = load(APP_H)

old = '''#define CMD_UP_BTN_STATE      0xF0    // 按键状态变化上报：AB 08 F0 | ch | 按键值 | 校验
#define CMD_UP_DOOR_STATE     0xF1    // 关门状态变化上报：AB 08 F1 | S1 | S2 | S3 | 校验
#define UP_REPORT_MAX         3       // 同一次变化最多上报几次
#define UP_REPORT_GAP         500     // 两次上报之间的间隔（ms）：0 / 500 / 1000
#define UP_KEY_COOLDOWN       300     // 同层同键重复触发的最小间隔（ms），用来滤掉按键抖动
#define UP_BUS_IDLE_MIN       20      // 最近多少 ms 没收到上位机数据才允许上报（ms）'''
assert t.count(old) == 1, 'UP_* 宏块未找到'

new = '''#define CMD_UP_BTN_STATE      0xF0    // 按键状态变化上报：AB 08 F0 | ch | 按键值 | 序号 | 校验
#define CMD_UP_DOOR_STATE     0xF1    // 关门状态变化上报：AB 09 F1 | S1 | S2 | S3 | 序号 | 校验
#define CMD_UP_ACK            0xF8    // 上位机应答：AA 06 01 F8 | 上报类型 | 序号 | 校验
#define UP_REPORT_MAX         3       // 同一次变化最多上报几次（第1次 + 2次重发）
#define UP_REPORT_GAP         1000    // 两次上报之间的间隔（ms）
#define UP_KEY_COOLDOWN       300     // 同层同键重复触发的最小间隔（ms），用来滤掉按键抖动
#define UP_BUS_IDLE_MIN       20      // 最近多少 ms 没收到上位机数据才允许上报（ms）'''
t = t.replace(old, new, 1)

old2 = 'void Report_Ack(void);                                    // 上位机应答 -> 停止重发'
assert t.count(old2) == 1
t = t.replace(old2, 'void Report_Ack(uint8_t type, uint8_t seq);            // 上位机应答 -> 停止重发')
save(APP_H, t)

# =====================================================================
# APP.c
# =====================================================================
t = load(APP_C)

# 1) 上报任务结构体加序号字段
old = '''	uint8_t  retry;      // 已发送次数
	uint8_t  acked;      // 1=已收到应答
	uint32_t last_tx;    // 上次发送时间'''
assert t.count(old) == 1
t = t.replace(old, '''	uint8_t  retry;      // 已发送次数
	uint8_t  acked;      // 1=已收到应答
	uint8_t  seq;        // 本次上报序号（上位机 ACK 时原样带回）
	uint32_t last_tx;    // 上次发送时间''', 1)

# 2) Report_Send 支持自动追加序号
old = '''static void Report_Send(uint8_t type, const uint8_t *data, uint8_t len)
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
}'''
assert t.count(old) == 1, 'Report_Send 未找到'

new = '''static void Report_Send(uint8_t type, const uint8_t *data, uint8_t len, uint8_t seq)
{
	uint8_t tx[10];
	uint8_t i, sum = 0;

	tx[0] = 0xAB;
	tx[1] = (uint8_t)(len + 5);      // 头+长+指令+数据+序号+校验
	tx[2] = type;
	for(i = 0; i < len; i++)
	{
		tx[3 + i] = data[i];
	}
	tx[3 + len] = seq;               // 序号：上位机 ACK 时需原样带回
	for(i = 0; i < (uint8_t)(len + 4); i++)
	{
		sum += tx[i];
	}
	tx[4 + len] = sum;

	PC485_Send(tx, (uint8_t)(len + 5));
}'''
t = t.replace(old, new, 1)

# 3) Report_Queue 生成新序号
old = '''static void Report_Queue(uint8_t type, const uint8_t *data, uint8_t len)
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
}'''
assert t.count(old) == 1, 'Report_Queue 未找到'

new = '''static void Report_Queue(uint8_t type, const uint8_t *data, uint8_t len)
{
	static uint8_t next_seq = 1;

	Report_Task.type    = type;
	Report_Task.len     = len;
	Report_Task.retry   = 0;
	Report_Task.acked   = 0;
	Report_Task.last_tx = 0;
	Report_Task.seq     = next_seq++;
	if(next_seq == 0) next_seq = 1;                 // 0 保留
	for(uint8_t i = 0; i < len && i < 3; i++)
	{
		Report_Task.data[i] = data[i];
	}
}'''
t = t.replace(old, new, 1)

# 4) Report_Ack 带类型和序号校验
old = '''void Report_Ack(void)
{
	if(Report_Task.type != 0)
	{
		Report_Task.acked = 1;
		Report_Task.type  = 0;        // 已确认，结束任务
	}
}'''
assert t.count(old) == 1, 'Report_Ack 未找到'

new = '''void Report_Ack(uint8_t type, uint8_t seq)
{
	// 只有类型和序号都对上，才算真的收到应答
	if((Report_Task.type != 0) && (type == Report_Task.type) && (seq == Report_Task.seq))
	{
		Report_Task.acked = 1;
		Report_Task.type  = 0;        // 已确认，结束任务
	}
}'''
t = t.replace(old, new, 1)

# 5) Report_Process 发送时带序号
old = '''	Report_Send(Report_Task.type, Report_Task.data, Report_Task.len);'''
assert t.count(old) == 1
t = t.replace(old, '''	Report_Send(Report_Task.type, Report_Task.data, Report_Task.len, Report_Task.seq);''', 1)

# 6) 接收端：不再"任何合法帧都算应答"，改为解析 ACK 帧
old = '''							RX_Receive_State = 1;
							UART_RxIndx = 0;
							Heartbeat_Pack = 4;
							Report_Ack();               // 新增逻辑：上位机应答，停止重发'''
assert t.count(old) == 1, '接收端应答点未找到'

new = '''							// 新增逻辑：ACK 帧（AA 06 01 F8 | 类型 | 序号 | 校验）直接处理，不进命令队列
							if((SYS_RX_Data[3] == CMD_UP_ACK) && (SYS_RX_Data[1] >= 7))
							{
								Report_Ack(SYS_RX_Data[4], SYS_RX_Data[5]);
								Heartbeat_Pack = 4;
							}
							else
							{
								RX_Receive_State = 1;
								Heartbeat_Pack = 4;
							}
							UART_RxIndx = 0;'''
t = t.replace(old, new, 1)

# 7) 头注释更新
t = t.replace('''         没应答则每 100ms 重发一次，最多发 3 次；''',
              '''         没应答则每 1000ms 重发一次，最多发 3 次（共 3 帧）；''', 1)

save(APP_C, t)

# =====================================================================
# 校验
# =====================================================================
for p in (APP_H, APP_C):
    raw = open(p, 'rb').read()
    raw.decode('gb18030')
    body = raw.decode('gb18030').replace('\r\n', '\n')
    assert body.count('{') == body.count('}'), f'{p} 括号不平衡'
print('ACK PATCH OK')
