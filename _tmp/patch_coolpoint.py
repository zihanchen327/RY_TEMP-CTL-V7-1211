# -*- coding: utf-8 -*-
"""0x07 支持“老化温度 + 降温温度”两个设定值；0x0D 返回 4 字节。"""
import os
import re

BASE = 'APP V6'


def rd(p):
    return open(os.path.join(BASE, p), 'rb').read().decode('gb18030')


def wr(p, t):
    t = t.replace('\r\n', '\n').replace('\n', '\r\n')
    open(os.path.join(BASE, p), 'wb').write(t.encode('gb18030'))


def line_start(t, pos):
    return t.rfind('\r\n', 0, pos) + 2


def match_brace(t, brace_pos):
    depth = 0
    for j in range(brace_pos, len(t)):
        if t[j] == '{':
            depth += 1
        elif t[j] == '}':
            depth -= 1
            if depth == 0:
                return j + 1
    raise AssertionError('brace not closed')


# =====================================================================
# APP.h
# =====================================================================
p = r'HARDWARE\inc\APP.h'
t = rd(p)

t2 = re.sub(r'(#define Set_Temp\s+0x07\s*)//[^\r\n]*',
            r'\1//设置老化温度和降温温度（第1个老化温度、第2个降温温度，单位0.1℃）', t, count=1)
assert t2 != t, 'Set_Temp 注释未匹配'
t = t2

t2 = re.sub(r'(#define Get_Set_Temp\s+0x0D\s*)//[^\r\n]*',
            r'\1//读取设定温度（4字节：先老化温度、后降温温度）', t, count=1)
assert t2 != t, 'Get_Set_Temp 注释未匹配'
t = t2

old = '#define HEAT_OT_MARGIN_C        10.0f'
assert old in t
t = t.replace(old,
              '#define COOL_DEFAULT_OFFSET     2.0f     //未下发降温温度时的默认值：老化温度 + 该值\r\n'
              '#define HEAT_OT_MARGIN_C        10.0f', 1)

old = 'extern bool PID_EN[MAX_PID_CHANNEL];     // 每层独立PID使能\r\n'
assert old in t
t = t.replace(old, old + 'extern float CoolPoint[MAX_PID_CHANNEL]; // 每层降温温度（℃）：达到即开降温口+排风\r\n', 1)
wr(p, t)

# =====================================================================
# APP.c
# =====================================================================
p = r'HARDWARE\src\APP.c'
t = rd(p)

# ---- 1) 定义 CoolPoint ----
m = re.search(r'uint32_t PWM_MAX_SCALE\[MAX_PID_CHANNEL\] = \{[^}]*\};[^\r\n]*\r\n', t)
assert m, 'PWM_MAX_SCALE 定义未找到'
ins = ('float CoolPoint[MAX_PID_CHANNEL] = {27.0f + COOL_DEFAULT_OFFSET,\r\n'
       '                                       27.0f + COOL_DEFAULT_OFFSET,\r\n'
       '                                       27.0f + COOL_DEFAULT_OFFSET}; // 降温温度（℃）\r\n')
t = t[:m.end()] + ins + t[m.end():]

# ---- 2) Set_Temp ----
s = line_start(t, t.index('case Set_Temp:'))
e = line_start(t, t.index('case Get_Set_Temp:'))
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
t = t[:s] + NEW_SET + t[e:]

# ---- 3) Get_Set_Temp ----
s = line_start(t, t.index('case Get_Set_Temp:'))
b = t.index('{', s)
e = match_brace(t, b)
if t[e:e + 2] == '\r\n':
    e += 2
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
t = t[:s] + NEW_GET + t[e:]

# ---- 4) TIM8 降温判定 ----
s = line_start(t, t.index('if (PidCh[ch].NowError < -2)'))
e = line_start(t, t.index('ChannelConfig[ch].FS_OFF = true;', s))
NEW_OT = '''\t\t\t\t\t\t// 降温：实测温度 >= 降温温度 开降温口+排风；回落到 <= 老化温度 再关
\t\t\t\t\t\tif (tem_data >= CoolPoint[ch])
\t\t\t\t\t\t{
\t\t\t\t\t\t\t\tChannelConfig[ch].Superheat = true;
\t\t\t\t\t\t\t\tPidCh[ch].SumError = 0.0f;          // 清零积分
\t\t\t\t\t\t}
\t\t\t\t\t\telse if (ChannelConfig[ch].Superheat && (tem_data <= SetPoint[ch]))
\t\t\t\t\t\t{
\t\t\t\t\t\t\t\tChannelConfig[ch].Superheat = false;
\t\t\t\t\t\t}

'''
t = t[:s] + NEW_OT + t[e:]

wr(p, t)

# =====================================================================
# 校验
# =====================================================================
for p in [r'HARDWARE\inc\APP.h', r'HARDWARE\src\APP.c']:
    raw = open(os.path.join(BASE, p), 'rb').read()
    raw.decode('gb18030')
    assert raw.count(b'\r\n') == raw.count(b'\n'), p
    print('ok', p, len(raw))
print('PATCH OK')
