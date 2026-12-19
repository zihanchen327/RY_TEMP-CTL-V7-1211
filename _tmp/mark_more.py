# -*- coding: utf-8 -*-
"""补充标记：文件头说明 + 输入脚定义 + Get_In_IO + PID.h"""
import os
import re

BASE = 'APP V6'
FILES = {
    r'Core\Inc\main.h': 'gb18030',
    r'HARDWARE\inc\APP.h': 'gb18030',
    r'HARDWARE\inc\PID.h': 'gb18030',
    r'HARDWARE\inc\IO.h': 'gb18030',
    r'HARDWARE\src\IO.c': 'gb18030',
    r'HARDWARE\src\APP.c': 'gb18030',
    r'HARDWARE\src\PID.c': 'gb18030',
}
texts = {rel: open(os.path.join(BASE, rel), 'rb').read().decode(enc) for rel, enc in FILES.items()}

NOTE = '/* 本文件中标注“新增逻辑”的段落，是“掌锐离线老化柜上3层”改造新增/改写的逻辑 */\r\n'


def rep(rel, old, new, count=1):
    t = texts[rel]
    got = t.count(old)
    assert got == count, f'{rel}: 期望 {count}，实际 {got}: {old[:40]}'
    texts[rel] = t.replace(old, new)


# 文件头说明
rep(r'Core\Inc\main.h', '#define __MAIN_H\r\n', '#define __MAIN_H\r\n\r\n' + NOTE)
rep(r'HARDWARE\inc\APP.h', '#define __APP_H_\r\n', '#define __APP_H_\r\n\r\n' + NOTE)
rep(r'HARDWARE\inc\PID.h', '#define __PID_H_\r\n', '#define __PID_H_\r\n\r\n' + NOTE)
rep(r'HARDWARE\inc\IO.h', '#define __IO_H_\r\n', '#define __IO_H_\r\n\r\n' + NOTE)
rep(r'HARDWARE\src\IO.c', '#include "IO.h"\r\n', '#include "IO.h"\r\n\r\n' + NOTE)
rep(r'HARDWARE\src\APP.c', '#include "RTD_Driver.h"\r\n', '#include "RTD_Driver.h"\r\n\r\n' + NOTE)
t = texts[r'HARDWARE\src\PID.c']
new, n = re.subn(r'(#include "PID\.h"[ \t]*\r\n)', '\\1\r\n' + NOTE, t, count=1)
assert n == 1, 'PID.c include 行未匹配'
texts[r'HARDWARE\src\PID.c'] = new

# main.h：输入脚定义段
t = texts[r'Core\Inc\main.h']
new, n = re.subn(r'(?m)^(#define\s+X00\s+!PEin\(4\)[^\r\n]*\r\n)',
                 '/* 新增逻辑：以下输入语义按“掌锐离线老化柜上3层”重排（引脚编号未变） */\r\n\\1', t, count=1)
assert n == 1, 'main.h X00 定义行未匹配'
texts[r'Core\Inc\main.h'] = new

# PID.h：通道数定义
rep(r'HARDWARE\inc\PID.h', '#define MAX_PID_CHANNEL 3         // PID通道数（掌锐离线老化柜上3层：1/2/3层）',
    '#define MAX_PID_CHANNEL 3         // 新增逻辑：PID通道数（掌锐离线老化柜上3层：1/2/3层）')

# IO.c：Get_In_IO 输入位图
rep(r'HARDWARE\src\IO.c', 'void Get_In_IO(uint8_t* Data)\r\n{',
    '/* ===== 新增逻辑：输入位图含义按“上3层”更新（位序不变） ===== */\r\nvoid Get_In_IO(uint8_t* Data)\r\n{')

# 写回
for rel, enc in FILES.items():
    t = texts[rel].replace('\r\n', '\n').replace('\n', '\r\n')
    open(os.path.join(BASE, rel), 'wb').write(t.encode(enc))

# 校验
for rel, enc in FILES.items():
    body = open(os.path.join(BASE, rel), 'rb').read().decode(enc).replace('\r\n', '\n')
    bad = [l for l in body.splitlines() if '新增' in l and '新增逻辑' not in l]
    assert not bad, (rel, bad)
    assert body.count('{') == body.count('}'), rel
print('EXTRA MARK OK')
