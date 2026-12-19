# -*- coding: utf-8 -*-
"""生成测试用 485 指令（HEX），校验 = 前面所有字节累加取低 8 位。"""


def frame(cmd, data):
    payload = [0x01, cmd] + list(data)
    f = [0xAA, len(payload) + 3] + payload
    f.append(sum(f) & 0xFF)
    return ' '.join(f'{b:02X}' for b in f)


tests = [
    ('读1层设定温度(老化+降温)', 0x0D, [0x00]),
    ('读2层设定温度', 0x0D, [0x01]),
    ('读3层设定温度', 0x0D, [0x02]),
    ('设1层:老化60.0 降温63.0', 0x07, [0x00, 0x02, 0x58, 0x02, 0x76]),
    ('设2层:老化55.0 降温58.0', 0x07, [0x01, 0x02, 0x26, 0x02, 0x44]),
    ('设3层:老化50.0 降温53.0', 0x07, [0x02, 0x01, 0xF4, 0x02, 0x12]),
    ('读1层当前温度', 0x09, [0x00]),
    ('读2层当前温度', 0x09, [0x01]),
    ('读3层当前温度', 0x09, [0x02]),
    ('1层启动老化', 0x08, [0x00, 0x01]),
    ('1层停止', 0x08, [0x00, 0x00]),
    ('2层启动老化', 0x08, [0x01, 0x01]),
    ('3层启动老化', 0x08, [0x02, 0x01]),
    ('读所有区域PID使能', 0x0E, []),
    ('读区域状态', 0x0F, []),
    ('读错误状态', 0x20, []),
    ('越界测试:读第4层设定(应报无效)', 0x0D, [0x03]),
    ('越界测试:设第4层温度(应报无效)', 0x07, [0x03, 0x01, 0xF4, 0x02, 0x12]),
    ('读PWM量程(全部)', 0x11, [0xFF]),
    ('读1层PWM量程', 0x11, [0x00]),
]

for name, cmd, data in tests:
    print(f'{frame(cmd, data):<36s} | {cmd:#04X} | {name}')

print()
print('--- 关键应答帧校验示例 ---')
# 0x0D 层1: 老化 600+3? 用 600/630
data = [0x11, 0x58, 0x02, 0x76, 0x02]
f = [0xAB, len(data) + 4] + data
f.append(sum(f[1:]) & 0xFF)
print('0x0D 回 AB 08 11 58 02 76 02 XX ->', ' '.join(f'{b:02X}' for b in f))
# 0x0E 回 001? 例 1层启动
data = [0x11, 0x01, 0x00, 0x00]
f = [0xAB, len(data) + 4] + data
f.append(sum(f[1:]) & 0xFF)
print('0x0E 回 AB 07 11 01 00 00 XX ->', ' '.join(f'{b:02X}' for b in f))
# 0x0F
data = [0x11, 0x01, 0x00, 0x02]
f = [0xAB, len(data) + 4] + data
f.append(sum(f[1:]) & 0xFF)
print('0x0F 回 AB 07 11 01 00 02 XX ->', ' '.join(f'{b:02X}' for b in f))
# 0x20 错误码 0x04
data = [0x11, 0x04]
f = [0xAB, len(data) + 4] + data
f.append(sum(f[1:]) & 0xFF)
print('0x20 回 AB 05 11 04 XX      ->', ' '.join(f'{b:02X}' for b in f))
# 操作应答
print('操作成功 AB 04 11 15 | 无效指令 AB 04 03 07 | 校验错 AB 04 AA AE')
