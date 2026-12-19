# -*- coding: utf-8 -*-
import os
import sys

sys.stdout.reconfigure(encoding='utf-8')
files = [r'Core\Inc\main.h', r'HARDWARE\inc\APP.h', r'HARDWARE\inc\PID.h', r'HARDWARE\inc\IO.h',
         r'HARDWARE\src\IO.c', r'HARDWARE\src\APP.c', r'HARDWARE\src\PID.c']
base = 'APP V6'
for rel in files:
    p = os.path.join(base, rel)
    raw = open(p, 'rb').read()
    raw.decode('gb18030')
    t = raw.decode('gb18030').replace('\r\n', '\n')
    marks = [(i, l.strip()) for i, l in enumerate(t.splitlines(), 1) if '新增逻辑' in l]
    print(f'{rel:28s} 行数={len(t.splitlines()):>4}  标记={len(marks):>2}  CRLF={raw.count(b"\r\n")==raw.count(b"\n")}  括号={t.count("{")-t.count("}")}')
    for i, l in marks:
        print(f'    {i:>4}: {l[:86]}')
