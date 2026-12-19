# -*- coding: utf-8 -*-
"""简化按键上报：去掉冷却时间/静态记录，只保留必要的层号校验"""
import os

BASE = 'APP V6'
APP_C = os.path.join(BASE, r'HARDWARE\src\APP.c')
APP_H = os.path.join(BASE, r'HARDWARE\inc\APP.h')
IO_C = os.path.join(BASE, r'HARDWARE\src\IO.c')


def load(p):
    return open(p, 'rb').read().decode('gb18030').replace('\r\n', '\n')


def save(p, t):
    open(p, 'wb').write(t.replace('\n', '\r\n').encode('gb18030'))


# ---------- APP.c ----------
t = load(APP_C)
old = '''void Report_Button_Change(uint8_t ch, uint8_t btn_val)
{
	uint8_t d[3];
	static uint32_t last_tick[MAX_PID_CHANNEL] = {0, 0, 0};
	static uint8_t  last_val[MAX_PID_CHANNEL]  = {0, 0, 0};

	if(ch >= MAX_PID_CHANNEL) return;

#if (UP_KEY_COOLDOWN > 0)
	// 可选：同层同键在 UP_KEY_COOLDOWN 内重复触发视为抖动（默认关闭）
	if((last_val[ch] == btn_val) && ((uwTick - last_tick[ch]) < UP_KEY_COOLDOWN))
	{
		return;
	}
#endif
	last_val[ch]  = btn_val;
	last_tick[ch] = uwTick;

	d[0] = ch;
	d[1] = btn_val;
	Report_Queue(CMD_UP_BTN_STATE, d, 2);
}'''
assert t.count(old) == 1, 'Report_Button_Change 未找到'
new = '''void Report_Button_Change(uint8_t ch, uint8_t btn_val)
{
	uint8_t d[2];

	if(ch >= MAX_PID_CHANNEL) return;

	d[0] = ch;                        // 层号 0=1层 1=2层 2=3层
	d[1] = btn_val;                   // 1=启动 2=停止
	Report_Queue(CMD_UP_BTN_STATE, d, 2);
}'''
t = t.replace(old, new, 1)
save(APP_C, t)

# ---------- APP.h：删掉不再使用的冷却宏 ----------
t = load(APP_H)
lines = t.split('\n')
out = [l for l in lines if 'UP_KEY_COOLDOWN' not in l]
assert len(out) == len(lines) - 1, 'UP_KEY_COOLDOWN 删除失败'
t = '\n'.join(out)
save(APP_H, t)

# ---------- IO.c：边沿检测保留，但去掉多余返回值 ----------
t = load(IO_C)
old = '''bool Report_Start_Edge(uint8_t ch, bool pressed)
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
}'''
assert t.count(old) == 1, 'Report_Start_Edge 未找到'
new = '''void Report_Start_Edge(uint8_t ch, bool pressed)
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
}'''
t = t.replace(old, new, 1)

# 声明同步
t = t.replace('bool Report_Start_Edge(uint8_t ch, bool pressed);',
              'void Report_Start_Edge(uint8_t ch, bool pressed);')
save(IO_C, t)

# ---------- APP.h 声明 ----------
t = load(APP_H)
old = 'bool Report_Start_Edge(uint8_t ch, bool pressed);         // 启动键上升沿检测'
assert t.count(old) == 1, 'APP.h 中 Report_Start_Edge 声明未找到'
t = t.replace(old, 'void Report_Start_Edge(uint8_t ch, bool pressed);         // 启动键上升沿检测')
save(APP_H, t)

for p in (APP_C, APP_H, IO_C):
    raw = open(p, 'rb').read()
    raw.decode('gb18030')
    body = raw.decode('gb18030').replace('\r\n', '\n')
    assert body.count('{') == body.count('}'), f'{p} 括号不平衡'
print('SIMPLIFY BUTTON OK')
