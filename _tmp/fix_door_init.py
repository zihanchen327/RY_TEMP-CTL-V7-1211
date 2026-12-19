# -*- coding: utf-8 -*-
"""修复：上电后第一次关门检测把"无效初值 0xFF"当成一次变化，误发一帧上报。
   改为：第一次只记录，不上报。"""
import os

P = os.path.join('APP V6', r'HARDWARE\src\IO.c')
t = open(P, 'rb').read().decode('gb18030').replace('\r\n', '\n')

old = '''static void Door_State_Check(void)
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
}'''
assert t.count(old) == 1, f'匹配 {t.count(old)} 次'

new = '''static void Door_State_Check(void)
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
t = t.replace(old, new, 1)

open(P, 'wb').write(t.replace('\n', '\r\n').encode('gb18030'))

raw = open(P, 'rb').read()
raw.decode('gb18030')
body = raw.decode('gb18030').replace('\r\n', '\n')
assert body.count('{') == body.count('}')
print('DOOR INIT FIX OK')
