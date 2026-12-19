# -*- coding: utf-8 -*-
"""修复编译错误：
1) MAX_PID_CHANNEL 定义移到 main.h 顶部（IO.h 在 APP.h 之前就被展开，原位置太靠后）
2) PID.c 的 SetPoint 初值仍按 4 通道
"""
import os

BASE = 'APP V6'


def rd(p):
    return open(os.path.join(BASE, p), 'rb').read().decode('gb18030')


def wr(p, t):
    t = t.replace('\r\n', '\n').replace('\n', '\r\n')
    open(os.path.join(BASE, p), 'wb').write(t.encode('gb18030'))


# ---------- main.h：把通道数定义提到最前面 ----------
p = r'Core\Inc\main.h'
t = rd(p)
assert '#define MAX_PID_CHANNEL' not in t
old = '#ifndef __MAIN_H\r\n#define __MAIN_H\r\n'
assert old in t, 'main.h 头部未匹配'
new = ('#ifndef __MAIN_H\r\n#define __MAIN_H\r\n\r\n'
       '/* 通道数：掌锐离线老化柜上3层 = 1/2/3 层。\r\n'
       '   IO.h / APP.h 会在 PID.h 之前被展开，所以必须在这里定义。 */\r\n'
       '#define MAX_PID_CHANNEL 3\r\n')
t = t.replace(old, new, 1)
wr(p, t)

# ---------- PID.h：改成兜底定义，避免重复定义 ----------
p = r'HARDWARE\inc\PID.h'
t = rd(p)
old = '#define MAX_PID_CHANNEL 3         // PID通道数（掌锐离线老化柜上3层：1/2/3层）\r\n'
assert old in t, 'PID.h 定义行未匹配'
new = ('#ifndef MAX_PID_CHANNEL\r\n'
       '#define MAX_PID_CHANNEL 3         // PID通道数（掌锐离线老化柜上3层：1/2/3层）\r\n'
       '#endif\r\n')
t = t.replace(old, new, 1)
wr(p, t)

# ---------- PID.c：4 通道初值 -> 3 ----------
p = r'HARDWARE\src\PID.c'
t = rd(p)
assert '{27.0f, 27.0f, 27.0f, 27.0f}' in t
t = t.replace('float SetPoint[MAX_PID_CHANNEL] = {27.0f, 27.0f, 27.0f, 27.0f}; //（新增4通道）',
              'float SetPoint[MAX_PID_CHANNEL] = {27.0f, 27.0f, 27.0f}; // 三通道独立目标温度')
t = t.replace('// 四通道独立PID实例', '// 三通道独立PID实例')
t = t.replace('// 四通道独立目标温度（默认27℃）', '// 三通道独立目标温度（默认27℃）')
wr(p, t)

# ---------- 校验 ----------
for p in [r'Core\Inc\main.h', r'HARDWARE\inc\PID.h', r'HARDWARE\src\PID.c']:
    raw = open(os.path.join(BASE, p), 'rb').read()
    raw.decode('gb18030')
    assert raw.count(b'\r\n') == raw.count(b'\n'), p
    print('ok', p, len(raw))
print('FIX OK')
