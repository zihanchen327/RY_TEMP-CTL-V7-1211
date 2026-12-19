# -*- coding: utf-8 -*-
import os
import sys

sys.stdout.reconfigure(encoding='utf-8')
base = r'D:\Desktop\xc\XC_TEMPT100_V3(260606)\XC_TEMPT100_V4'
targets = [
    r'HARDWARE\Src\Application.c',
    r'HARDWARE\Src\RS485.c',
    r'HARDWARE\Inc\Application.h',
    r'HARDWARE\Inc\RS485.h',
]
for rel in targets:
    p = os.path.join(base, rel)
    raw = open(p, 'rb').read()
    try:
        t = raw.decode('utf-8')
        enc = 'utf-8'
    except UnicodeDecodeError:
        t = raw.decode('gb18030')
        enc = 'gb18030'
    print('=' * 25, rel, enc)
    for i, line in enumerate(t.replace('\r\n', '\n').splitlines(), 1):
        print(f'{i:>4}|{line}')
