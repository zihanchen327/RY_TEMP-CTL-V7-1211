# -*- coding: utf-8 -*-
"""修 0x07 越界无回复（SYS_RX_Data[1] 被 break 复用污染）"""
import os

P = os.path.join('APP V6', r'HARDWARE\src\APP.c')
t = open(P, 'rb').read().decode('gb18030').replace('\r\n', '\n')

old_head = '''    uint8_t  ch = 0, i = 0;
    ErrorStatus eeprom_status = ERROR;
    uint16_t temp_val = 0;

    // 基础校验：数据包最小长度（头+长+指令+校验位）
    if (SYS_RX_Data[1] < 4)
{
'''
# 用更宽松的匹配：只替换声明段 + 长度判断那一句
old_decl = '''    uint8_t  ch = 0, i = 0;
    ErrorStatus eeprom_status = ERROR;
    uint16_t temp_val = 0;
'''
assert t.count(old_decl) == 1, '声明段匹配失败'
new_decl = '''    uint8_t  ch = 0, i = 0;
    ErrorStatus eeprom_status = ERROR;
    uint16_t temp_val = 0;

    // 新增逻辑：先保存报文长度。原代码多处 break 会把 SYS_RX_Data[1] 的值写坏
    //           （越界时 break 前没有把长度 bytes 存下来），导致 0x07 越界后完全无应答。
    uint8_t  bytes = SYS_RX_Data[1];
'''
t = t.replace(old_decl, new_decl, 1)

old_chk = '''    // 基础校验：数据包最小长度（头+长+指令+校验位）
    if (SYS_RX_Data[1] < 4)
'''
assert t.count(old_chk) == 1, '长度判断匹配失败'
t = t.replace(old_chk, '''    // 基础校验：数据包最小长度（头+长+指令+校验位）
    if (bytes < 4)
''', 1)

# 各处把 SYS_RX_Data[1] 用作"长度"的地方，改用 bytes
replacements = [
    ('if (SYS_RX_Data[1] < (4 + 4))', 'if (bytes < (4 + 4))'),
    ('if (ch >= MAX_PID_CHANNEL || SYS_RX_Data[1] < (4 + 2))', 'if (ch >= MAX_PID_CHANNEL || bytes < (4 + 2))'),
    ('if (SYS_RX_Data[1] >= (4 + 6))', 'if (bytes >= (4 + 6))'),
    ('if (ch >= MAX_PID_CHANNEL || SYS_RX_Data[1] < ( sizeof(PID_HandleTypeDef)))',
     'if (ch >= MAX_PID_CHANNEL || bytes < ( sizeof(PID_HandleTypeDef)))'),
    ('if (ch >= MAX_PID_CHANNEL || SYS_RX_Data[1] < (4 + 1))', 'if (ch >= MAX_PID_CHANNEL || bytes < (4 + 1))'),
]
for old, new in replacements:
    n = t.count(old)
    print(f'{old[:60]:<62s} 出现{n}次')
    t = t.replace(old, new)

# 转发用长度（只改注释行，不动那行已被注释掉的代码）
n = t.count('\t\tRS485_Send(SYS_RX_Data,SYS_RX_Data[1]); \t//转发接收到的指令')
assert n == 1, f'转发行匹配 {n} 次'
t = t.replace('\t\tRS485_Send(SYS_RX_Data,SYS_RX_Data[1]); \t//转发接收到的指令',
              '\t\tRS485_Send(SYS_RX_Data, bytes); \t//转发接收到的指令')

open(P, 'wb').write(t.replace('\n', '\r\n').encode('gb18030'))
print('FIX OK')
