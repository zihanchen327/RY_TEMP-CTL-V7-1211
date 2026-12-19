# -*- coding: utf-8 -*-
"""把"按位置展开"的批量应答改成"ch + 值"形式，便于以后改层数复用。
0x0F：AB 05 11 | ch | 值 | 校验（每层一条）
0x0E：AB 05 11 | ch | 值 | 校验（每层一条）
"""
import os

BASE = 'APP V6'
APP_C = os.path.join(BASE, r'HARDWARE\src\APP.c')
APP_H = os.path.join(BASE, r'HARDWARE\inc\APP.h')


def load(p):
    return open(p, 'rb').read().decode('gb18030').replace('\r\n', '\n')


def save(p, t):
    open(p, 'wb').write(t.replace('\n', '\r\n').encode('gb18030'))


t = load(APP_C)

# ---------- 0x0F ----------
old = '''					// 新增逻辑：返回 3 字节——S1=1层、S2=2层、S3=3层
					//           值 0=空闲(AREA_WAIT)、1=启动(AREA_RUN)、2=停止(AREA_STOP)
					uint8_t state_data[MAX_PID_CHANNEL] = {0};
					__disable_irq();
					for(uint8_t i = 0; i < MAX_PID_CHANNEL; i++)
					{
							state_data[i] = (uint8_t)Area_State_Array[i];
					}
					__enable_irq();
					Return_DataFrame(&huart3, state_data, MAX_PID_CHANNEL);'''
assert t.count(old) == 1, '0x0F 块未找到'
new = '''					// 新增逻辑：每层单独回一条——AB 05 11 | ch | 值 | 校验
					//           不再按"位置"拼字节，层数变化时协议不变
					//           ch : 0=1层, 1=2层, 2=3层（通用层号）
					//           值 : 0=空闲, 1=启动, 2=停止
					for(uint8_t i = 0; i < MAX_PID_CHANNEL; i++)
					{
							uint8_t state_data[2];
							__disable_irq();
							state_data[1] = (uint8_t)Area_State_Array[i];
							__enable_irq();
							state_data[0] = i;                 // 层号
							Return_DataFrame(&huart3, state_data, 2);
					}'''
t = t.replace(old, new, 1)

# ---------- 0x0E ----------
old = '''				Data[0] = (uint8_t)PID_EN[0]; // 通道0使能状态
				Data[1] = (uint8_t)PID_EN[1]; // 通道1使能状态
				Data[2] = (uint8_t)PID_EN[2]; // 通道2使能状态
				Return_DataFrame(&huart3, Data, MAX_PID_CHANNEL); // 返回4字节状态数据 '''
assert t.count(old) == 1, '0x0E 块未找到'
new = '''				// 新增逻辑：每层单独回一条——AB 05 11 | ch | 值 | 校验（0=停用,1=使能）
				for(uint8_t i = 0; i < MAX_PID_CHANNEL; i++)
				{
						uint8_t en_data[2];
						__disable_irq();
						en_data[1] = (uint8_t)PID_EN[i];
						__enable_irq();
						en_data[0] = i;                    // 层号
						Return_DataFrame(&huart3, en_data, 2);
				}'''
t = t.replace(old, new, 1)

save(APP_C, t)

# ---------- APP.h 注释 ----------
t = load(APP_H)
old = '#define Get_PID_EN_4CH       			0x0E    // 获取PID使能状态（通道数见 MAX_PID_CHANNEL）'
assert t.count(old) == 1
t = t.replace(old, '#define Get_PID_EN_4CH       			0x0E    // 读PID使能（每层一条：AB 05 11 | ch | 值 | 校验）', 1)
old2 = '#define Get_Area_State      			0x0F    // 读取4区域状态（指令码0x0F）'
assert t.count(old2) == 1
t = t.replace(old2, '#define Get_Area_State      			0x0F    // 读区域状态（每层一条：AB 05 11 | ch | 值 | 校验）', 1)
save(APP_H, t)

for p in (APP_C, APP_H):
    raw = open(p, 'rb').read()
    raw.decode('gb18030')
    body = raw.decode('gb18030').replace('\r\n', '\n')
    assert body.count('{') == body.count('}'), f'{p} 括号不平衡'
print('PER-CHANNEL PATCH OK')
