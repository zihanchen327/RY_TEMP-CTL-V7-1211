# -*- coding: utf-8 -*-
"""1) 错误码重排：删 SYS_FAN4_ERR / SYS_SMOKE4_ERR，与《掌锐老化柜温控板定义》一致
   2) 0x0F 返回 S1=1层 / S2=2层 / S3=3层，值 0=空闲 1=启动 2=停止
   3) 校验改用 8 位截断，避免累加超过 0xFF 时出错"""
import os

BASE = 'APP V6'
H = os.path.join(BASE, r'HARDWARE\inc\APP.h')
C = os.path.join(BASE, r'HARDWARE\src\APP.c')

# ---------------- APP.h：错误码 ----------------
t = open(H, 'rb').read().decode('gb18030').replace('\r\n', '\n')
start = t.index('typedef enum')          # 第一个 typedef enum 就是系统错误码
start = t.index('typedef enum', t.index('// -------------------------- 系统错误码'))
end = t.index('} TEMP_ERR;') + len('} TEMP_ERR;')
NEW_ENUM = '''typedef enum
{
	SYS_OK								= 0x00,			//0 系统正常
	SYS_FAN1_ERR						= 0x01,			//1 1层风机过载错误
	SYS_FAN2_ERR						= 0x02,			//2 2层风机过载错误
	SYS_FAN3_ERR						= 0x03,			//3 3层风机过载错误
	SYS_PACK_ERR						= 0x04,			//4 心跳包异常
	SYS_SMOKE1_ERR						= 0x05,			//5 烟感1异常
	SYS_SMOKE2_ERR						= 0x06,			//6 烟感2异常
	SYS_SMOKE3_ERR						= 0x07,			//7 烟感3异常
	SYS_HEAT1_ERR						= 0x0A,     // 新增逻辑：10 1层加热过载
	SYS_HEAT2_ERR						= 0x0B,     // 新增逻辑：11 2层加热过载
	SYS_HEAT3_ERR						= 0x0C,     // 新增逻辑：12 3层加热过载
} TEMP_ERR;'''
t = t[:start] + NEW_ENUM + t[end:]
open(H, 'wb').write(t.replace('\n', '\r\n').encode('gb18030'))

# ---------------- APP.c：0x0F + 校验截断 ----------------
t = open(C, 'rb').read().decode('gb18030').replace('\r\n', '\n')

s = t.index('case Get_Area_State:')
s = t.rfind('\n', 0, s) + 1
b = t.index('{', s)
depth = 0
for j in range(b, len(t)):
    if t[j] == '{':
        depth += 1
    elif t[j] == '}':
        depth -= 1
        if depth == 0:
            e = j + 1
            break
# 把这一块（含 case 标签前的缩进）整体替换
NEW_AREA = '''case Get_Area_State:
\t\t\t\t{
\t\t\t\t\t// 新增逻辑：返回 3 字节——S1=1层、S2=2层、S3=3层
\t\t\t\t\t//           值 0=空闲(AREA_WAIT)、1=启动(AREA_RUN)、2=停止(AREA_STOP)
\t\t\t\t\tuint8_t state_data[MAX_PID_CHANNEL] = {0};
\t\t\t\t\t__disable_irq();
\t\t\t\t\tfor(uint8_t i = 0; i < MAX_PID_CHANNEL; i++)
\t\t\t\t\t{
\t\t\t\t\t\t\tstate_data[i] = (uint8_t)Area_State_Array[i];
\t\t\t\t\t}
\t\t\t\t\t__enable_irq();
\t\t\t\t\tReturn_DataFrame(&huart3, state_data, MAX_PID_CHANNEL);
\t\t\t\t\tRX_Receive_State = 0;
\t\t\t\t\tmemset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
\t\t\t\t\tbreak;
\t\t\t\t}'''
t = t[:s] + NEW_AREA + t[e:]

n = t.count('SYS_TX_Data[TempDataLength-1] = CheckSum; // 校验和字段')
assert n == 1, f'校验行匹配 {n} 次'
t = t.replace('SYS_TX_Data[TempDataLength-1] = CheckSum; // 校验和字段',
              'SYS_TX_Data[TempDataLength-1] = (uint8_t)(CheckSum & 0xFF); // 校验和字段（取低 8 位，累加超过 0xFF 也正确）')

open(C, 'wb').write(t.replace('\n', '\r\n').encode('gb18030'))
print('PATCH OK')
