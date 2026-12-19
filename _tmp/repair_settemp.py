# -*- coding: utf-8 -*-
"""修复上一次补丁把 Set_Temp / Get_Set_Temp 拼错的问题：重建这两段。"""
import os

BASE = 'APP V6'
P = os.path.join(BASE, r'HARDWARE\src\APP.c')

t = open(P, 'rb').read().decode('gb18030')


def line_start(text, pos):
    return text.rfind('\r\n', 0, pos) + 2


NEW_SET = '''\t\tcase Set_Temp:
\t\t\tch = SYS_RX_Data[4];
\t\t\tif (ch >= MAX_PID_CHANNEL || SYS_RX_Data[1] < (4 + 2))
\t\t\t{
\t\t\t\t\tresp_code = RESPONSE_VoidCom;
\t\t\t\t\tbreak;
\t\t\t}
\t\t\t// 第 1 个温度：老化温度（2 字节，高字节在前，0.1℃）
\t\t\ttemp_val = ((SYS_RX_Data[5] << 8) & 0xFF00) | (SYS_RX_Data[6] & 0x00FF);
\t\t\t__disable_irq();
\t\t\tSetPoint[ch] = (float)temp_val / 10.0f;

\t\t\tif (SYS_RX_Data[1] >= (4 + 6))          // 帧里带了第 2 个温度
\t\t\t{
\t\t\t\t// 第 2 个温度：降温温度（2 字节，高字节在前，0.1℃）
\t\t\t\ttemp_val = ((SYS_RX_Data[7] << 8) & 0xFF00) | (SYS_RX_Data[8] & 0x00FF);
\t\t\t\tCoolPoint[ch] = (float)temp_val / 10.0f;
\t\t\t}
\t\t\telse                                    // 老上位机只发一个温度
\t\t\t{
\t\t\t\tCoolPoint[ch] = SetPoint[ch] + COOL_DEFAULT_OFFSET;
\t\t\t}
\t\t\t// 降温点必须高于老化点，否则按默认回差处理
\t\t\tif (CoolPoint[ch] <= SetPoint[ch])
\t\t\t{
\t\t\t\tCoolPoint[ch] = SetPoint[ch] + COOL_DEFAULT_OFFSET;
\t\t\t}
\t\t\t__enable_irq();
\t\t\tReturn_OperateState(&huart3, resp_code);
\t\t\tbreak;

'''

NEW_GET = '''\t\t\t\tcase Get_Set_Temp:
\t\t\t\t\t{
\t\t\t\t\tch = SYS_RX_Data[4];
\t\t\t\t\tuint8_t set_temp_buf[4] = {0};              // 老化温度 2 字节 + 降温温度 2 字节
\t\t\t\t\tuint16_t aging_temp = 0, cool_temp = 0;     // 0.1℃ 单位
\t\t\t\t // 1. 合法性校验：区域号只支持 0 ~ MAX_PID_CHANNEL-1
\t\t\t\t\t\tif (ch >= MAX_PID_CHANNEL)
\t\t\t\t\t\t{
\t\t\t\t\t\t\t\tresp_code = RESPONSE_VoidCom;
\t\t\t\t\t\t\t\tReturn_OperateState(&huart3, resp_code);
\t\t\t\t\t\t\t\tRX_Receive_State = 0;
\t\t\t\t\t\t\t\tmemset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
\t\t\t\t\t\t\t\tbreak;
\t\t\t\t\t\t}
\t\t
\t\t\t\t\t\t// 2. 临界区保护读取（℃ → 0.1℃）
\t\t\t\t\t\t__disable_irq();
\t\t\t\t\t\taging_temp = (uint16_t)(SetPoint[ch] * 10.0f);
\t\t\t\t\t\tcool_temp  = (uint16_t)(CoolPoint[ch] * 10.0f);
\t\t\t\t\t\t__enable_irq();
\t\t
\t\t\t\t\t\t// 3. 返回 4 字节：先老化温度，后降温温度（低字节在前，与原 0x0D 一致）
\t\t\t\t\t\tset_temp_buf[0] = (uint8_t)(aging_temp & 0x00FF);
\t\t\t\t\t\tset_temp_buf[1] = (uint8_t)((aging_temp >> 8) & 0x00FF);
\t\t\t\t\t\tset_temp_buf[2] = (uint8_t)(cool_temp & 0x00FF);
\t\t\t\t\t\tset_temp_buf[3] = (uint8_t)((cool_temp >> 8) & 0x00FF);
\t\t\t\t\t\tReturn_DataFrame(&huart3, set_temp_buf, 4);
\t\t
\t\t\t\t\t\t// 4. 复位接收状态
\t\t\t\t\t\tRX_Receive_State = 0;
\t\t\t\t\t\tmemset(SYS_RX_Data, 0, sizeof(SYS_RX_Data));
\t\t\t\t\t\tbreak;
\t\t\t\t\t}

'''

# 起点：第一个 case Get_Set_Temp: 那一行（上一次拼错的位置）
first_case = t.index('case Get_Set_Temp:')
s = line_start(t, first_case)

# 终点：控制指定区域的PID_EN 之前的注释块
anchor = '//控制指定区域的PID_EN'
e = line_start(t, t.index(anchor, s))

assert s < e
assert 'case Set_Temp:' not in t, '文件里已不应再有 case Set_Temp:（确认是损坏态）'

t = t[:s] + NEW_SET + NEW_GET + t[e:]

# 校验：各 case 数量
for k, expect in [('case Set_Temp:', 1), ('case Get_Set_Temp:', 1), ('case Set_PID_EN:', 2)]:
    got = t.count(k)
    assert got == expect, f'{k} 出现 {got} 次，期望 {expect}'

t2 = t.replace('\r\n', '\n')
assert t2.count('{') == t2.count('}'), 'brace mismatch'

open(P, 'wb').write(t.replace('\r\n', '\n').replace('\n', '\r\n').encode('gb18030'))
print('REPAIRED, bytes', len(t))
