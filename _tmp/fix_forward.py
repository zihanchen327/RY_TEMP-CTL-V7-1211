# -*- coding: utf-8 -*-
"""修复：非本机地址的转发走错串口（RS485_Send->huart1 测温板总线）
   + 转发帧长度用保存的原始长度 bytes"""
import os

P = os.path.join('APP V6', r'HARDWARE\src\APP.c')
t = open(P, 'rb').read().decode('gb18030').replace('\r\n', '\n')

old = '\telse\t\t//不是自己的地址就转发出去\n\t{\n\t\tRS485_Send(SYS_RX_Data, bytes); \t//转发接收到的指令\n\t}'
assert t.count(old) == 1, f'转发分支匹配 {t.count(old)} 次'

new = '''\telse\t\t//不是自己的地址就转发出去
\t{
\t\t// 新增逻辑：转发必须走上位机所在的 485 总线（huart3），
\t\t//           原用 RS485_Send 会发到 huart1（测温板专用），上位机永远收不到。
\t\tPC485_Send(SYS_RX_Data, bytes);\t//转发接收到的指令
\t}'''
t = t.replace(old, new, 1)

open(P, 'wb').write(t.replace('\n', '\r\n').encode('gb18030'))

raw = open(P, 'rb').read()
raw.decode('gb18030')
body = raw.decode('gb18030').replace('\r\n', '\n')
assert body.count('{') == body.count('}')
assert 'PC485_Send(SYS_RX_Data, bytes);' in body
assert 'RS485_Send(SYS_RX_Data, bytes);' not in body
print('FORWARD FIX OK')
