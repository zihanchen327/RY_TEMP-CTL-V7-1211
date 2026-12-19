# -*- coding: utf-8 -*-
"""去掉按键额外冷却：消抖已由 Key_Debounce(连续8次采样) 完成"""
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
old = '#define UP_KEY_COOLDOWN       300     // 同层同键重复触发的最小间隔（ms），用来滤掉按键抖动'
assert t.count(old) == 1
t = t.replace(old,
              '#define UP_KEY_COOLDOWN       0       // 按键额外冷却（ms）：0=不冷却，消抖由 Key_Debounce 连续8次采样完成',
              1)
save(APP_H, t)

# ---------- APP.c ----------
t = load(APP_C)
old = '''	// 新增逻辑：同层同键在 UP_KEY_COOLDOWN 内重复触发，按按键抖动处理，忽略
	if((last_val[ch] == btn_val) && ((uwTick - last_tick[ch]) < UP_KEY_COOLDOWN))
	{
		return;
	}
	last_val[ch]  = btn_val;
	last_tick[ch] = uwTick;

'''
assert t.count(old) == 1, '冷却判断块未找到'

new = '''#if (UP_KEY_COOLDOWN > 0)
	// 可选：同层同键在 UP_KEY_COOLDOWN 内重复触发视为抖动（默认关闭）
	if((last_val[ch] == btn_val) && ((uwTick - last_tick[ch]) < UP_KEY_COOLDOWN))
	{
		return;
	}
#endif
	last_val[ch]  = btn_val;
	last_tick[ch] = uwTick;

'''
t = t.replace(old, new, 1)
save(APP_C, t)

for p in (APP_H, APP_C):
    raw = open(p, 'rb').read()
    raw.decode('gb18030')
    body = raw.decode('gb18030').replace('\r\n', '\n')
    assert body.count('{') == body.count('}')
print('COOLDOWN OFF OK')
