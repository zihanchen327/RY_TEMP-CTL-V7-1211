# -*- coding: utf-8 -*-
import sys

sys.stdout.reconfigure(encoding='utf-8')

raw = ('AB 34 11 00 00 00 00 00 00 00 00 E2 0B 07 08 98 0A 54 0A '
       '00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 '
       '00 00 00 00 00 00 00 00 00 00 00 00 41')
b = [int(x, 16) for x in raw.split()]
print(f'总字节={len(b)} 头={b[0]:#04X} 长度字段={b[1]} 状态={b[2]:#04X} 数据={len(b) - 5}')
data = b[3:-1]
print(f'校验={b[-1]:#04X} 计算={sum(b[1:-1]) & 0xFF:#04X}')
print()

for per in (16, 8):
    n = len(data) // per
    print(f'--- 假设每板 {per} 字节（{per // 2} 通道），共 {n} 板 ---')
    for board in range(n):
        seg = data[board * per:(board + 1) * per]
        if len(seg) < per:
            break
        vals = [(seg[c * 2] << 8) | seg[c * 2 + 1] for c in range(per // 2)]
        txt = ' '.join(f'{v / 100:8.2f}' for v in vals)
        print(f'  板{board}: {txt}')
    print()

# 所有非零值
print('--- 所有非零样本 ---')
for i in range(len(data) // 2):
    hi, lo = data[i * 2], data[i * 2 + 1]
    v = (hi << 8) | lo
    if v:
        print(f'  字节{i * 2:>2},{i * 2 + 1:>2}: {hi:02X} {lo:02X} = {v} -> {v / 100:.2f}C')
