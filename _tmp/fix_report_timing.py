# -*- coding: utf-8 -*-
"""调整上报节奏：重发间隔 100ms -> 500ms；补按键抖动抑制"""
import os

BASE = 'APP V6'
APP_H = os.path.join(BASE, r'HARDWARE\inc\APP.h')
APP_C = os.path.join(BASE, r'HARDWARE\src\APP.c')


def load(p):
    return open(p, 'rb').read().decode('gb18030').replace('\r\n', '\n')


def save(p, t):
    open(p, 'wb').write(t.replace('\n', '\r\n').encode('gb18030'))


# ---------- APP.h ----------
t = load(APP_H)
old = '#define UP_REPORT_GAP         100     // 两次上报之间的最小间隔（ms）'
assert t.count(old) == 1
t = t.replace(old, '''#define UP_REPORT_GAP         500     // 两次上报之间的间隔（ms）：0 / 500 / 1000
#define UP_KEY_COOLDOWN       300     // 同层同键重复触发的最小间隔（ms），用来滤掉按键抖动''')
save(APP_H, t)

# ---------- APP.c ----------
t = load(APP_C)
old = '''void Report_Button_Change(uint8_t ch, uint8_t btn_val)
{
	uint8_t d[3];
	d[0] = ch;
	d[1] = btn_val;
	Report_Queue(CMD_UP_BTN_STATE, d, 2);
}'''
assert t.count(old) == 1
new = '''void Report_Button_Change(uint8_t ch, uint8_t btn_val)
{
	uint8_t d[3];
	static uint32_t last_tick[MAX_PID_CHANNEL] = {0, 0, 0};
	static uint8_t  last_val[MAX_PID_CHANNEL]  = {0, 0, 0};

	if(ch >= MAX_PID_CHANNEL) return;

	// 新增逻辑：同层同键在 UP_KEY_COOLDOWN 内重复触发，按按键抖动处理，忽略
	if((last_val[ch] == btn_val) && ((uwTick - last_tick[ch]) < UP_KEY_COOLDOWN))
	{
		return;
	}
	last_val[ch]  = btn_val;
	last_tick[ch] = uwTick;

	d[0] = ch;
	d[1] = btn_val;
	Report_Queue(CMD_UP_BTN_STATE, d, 2);
}'''
t = t.replace(old, new, 1)
save(APP_C, t)

for p in (APP_H, APP_C):
    raw = open(p, 'rb').read()
    raw.decode('gb18030')
    body = raw.decode('gb18030').replace('\r\n', '\n')
    assert body.count('{') == body.count('}')
print('TIMING PATCH OK')
