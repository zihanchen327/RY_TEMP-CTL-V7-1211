# -*- coding: utf-8 -*-
"""只改关门上报：S1 S2 S3 -> ch + 值（每层一条）"""
import os

BASE = 'APP V6'
APP_C = os.path.join(BASE, r'HARDWARE\src\APP.c')
APP_H = os.path.join(BASE, r'HARDWARE\inc\APP.h')
IO_C = os.path.join(BASE, r'HARDWARE\src\IO.c')


def load(p):
    return open(p, 'rb').read().decode('gb18030').replace('\r\n', '\n')


def save(p, t):
    open(p, 'wb').write(t.replace('\n', '\r\n').encode('gb18030'))


# ---------- APP.c：Report_Door_Change 改为按层发送 ----------
t = load(APP_C)
old = '''void Report_Door_Change(void)
{
	uint8_t d[3];
	d[0] = (X07 != 0) ? 1 : 0;        //1层关门限位
	d[1] = (X10 != 0) ? 1 : 0;        //2层
	d[2] = (X11 != 0) ? 1 : 0;        //3层
	Report_Queue(CMD_UP_DOOR_STATE, d, 3);
}'''
assert t.count(old) == 1, 'Report_Door_Change 未找到'
new = '''void Report_Door_Change(void)
{
	uint8_t d[2];
	d[0] = Door_Change_Ch();          // 层号：0=1层 1=2层 2=3层
	d[1] = Door_Change_Val();         // 值：0=门没关 1=门已关到位
	Report_Queue(CMD_UP_DOOR_STATE, d, 2);
}'''
t = t.replace(old, new, 1)
save(APP_C, t)

# ---------- APP.h：注释 ----------
t = load(APP_H)
old = '#define CMD_UP_DOOR_STATE     0xF1    // 关门状态变化上报：AB 07 F1 | S1 | S2 | S3 | 校验'
assert t.count(old) == 1
t = t.replace(old, '#define CMD_UP_DOOR_STATE     0xF1    // 关门状态变化上报：AB 06 F1 | ch | 值 | 校验（ch:0/1/2=层, 值:0=没关 1=已关）', 1)

old2 = 'void Report_Door_Change(void);                            // 关门状态变化 -> 排队上报'
assert t.count(old2) == 1
t = t.replace(old2, old2 + '''
uint8_t Door_Change_Ch(void);                             // 本次变化的层号
uint8_t Door_Change_Val(void);                            // 本次变化后的门状态''', 1)
save(APP_H, t)

# ---------- IO.c：Door_State_Check 区分哪一层变了 ----------
t = load(IO_C)
old = '''static void Door_State_Check(void)
{
	static uint8_t last_door = 0xFF;           // 0xFF = 还没读过
	static uint8_t inited    = 0;              // 0 = 首次进入
	uint8_t door_now = 0;

	if(X07) door_now |= 0x01;
	if(X10) door_now |= 0x02;
	if(X11) door_now |= 0x04;

	if(!inited)                                // 新增逻辑：上电后第一次只记录，不上报
	{
		last_door = door_now;
		inited    = 1;
		return;
	}

	if(door_now != last_door)
	{
		last_door = door_now;
		Report_Door_Change();
	}
}'''
assert t.count(old) == 1, 'Door_State_Check 未找到'

new = '''/* 本次发生变化的层号和状态（给上报用） */
static uint8_t door_chg_ch  = 0;
static uint8_t door_chg_val = 0;

uint8_t Door_Change_Ch(void)  { return door_chg_ch;  }
uint8_t Door_Change_Val(void) { return door_chg_val; }

static void Door_State_Check(void)
{
	static uint8_t last_door = 0xFF;           // 0xFF = 还没读过
	static uint8_t inited    = 0;              // 0 = 首次进入
	uint8_t door_now = 0;
	uint8_t ch;

	if(X07) door_now |= 0x01;
	if(X10) door_now |= 0x02;
	if(X11) door_now |= 0x04;

	if(!inited)                                // 新增逻辑：上电后第一次只记录，不上报
	{
		last_door = door_now;
		inited    = 1;
		return;
	}

	if(door_now == last_door) return;

	// 新增逻辑：找出是哪一层的门状态变了，只上报这一层（ch + 值）
	for(ch = 0; ch < MAX_PID_CHANNEL; ch++)
	{
		if((door_now & (1u << ch)) != (last_door & (1u << ch)))
		{
			door_chg_ch  = ch;
			door_chg_val = (door_now & (1u << ch)) ? 1 : 0;
			last_door = door_now;
			Report_Door_Change();
			return;                            // 一次只报一层，其余变化下个周期再报
		}
	}

	last_door = door_now;
}'''
t = t.replace(old, new, 1)
save(IO_C, t)

for p in (APP_C, APP_H, IO_C):
    raw = open(p, 'rb').read()
    raw.decode('gb18030')
    body = raw.decode('gb18030').replace('\r\n', '\n')
    assert body.count('{') == body.count('}'), f'{p} 括号不平衡'
print('DOOR REPORT PATCH OK')
