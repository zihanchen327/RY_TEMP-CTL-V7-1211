# -*- coding: utf-8 -*-
import os
import sys

sys.stdout.reconfigure(encoding='utf-8')
total = 0
for dp, dn, fn in os.walk('APP V6'):
    if 'Drivers' in dp or 'CMSIS' in dp or 'MDK-ARM' in dp:
        continue
    for f in fn:
        if not f.endswith(('.c', '.h')):
            continue
        p = os.path.join(dp, f)
        raw = open(p, 'rb').read()
        try:
            t = raw.decode('utf-8')
        except UnicodeDecodeError:
            t = raw.decode('gb18030')
        lines = [(i, l.strip()) for i, l in enumerate(t.splitlines(), 1) if '新增' in l]
        if lines:
            print('##', os.path.relpath(p))
            for i, l in lines:
                print(f'  {i:>4}: {l[:100]}')
                total += 1
print('总计', total, '行含“新增”')
