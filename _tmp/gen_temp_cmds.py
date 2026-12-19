# -*- coding: utf-8 -*-
def frame(cmd, data):
    payload = [0x01, cmd] + list(data)
    f = [0xAA, len(payload) + 3] + payload
    f.append(sum(f) & 0xFF)
    return ' '.join(f'{b:02X}' for b in f)


tests = [
    ('读1层当前温度(0x09)', 0x09, [0x00]),
    ('读2层当前温度', 0x09, [0x01]),
    ('读3层当前温度', 0x09, [0x02]),
    ('读全部测温点(0x06)', 0x06, []),
    ('读1-1测温点(0x13:板0通道0)', 0x13, [0x00, 0x00]),
    ('读1-2测温点(板0通道1)', 0x13, [0x00, 0x01]),
    ('设测温板数量=1(0x12)', 0x12, [0x01]),
    ('设测温板数量=2', 0x12, [0x02]),
    ('设测温板数量=3', 0x12, [0x03]),
    ('读主板PT100(0x14)', 0x14, []),
    ('设1层采集通道=5(0x05)', 0x05, [0x00, 0x05]),
    ('设2层采集通道=6', 0x05, [0x01, 0x06]),
    ('设3层采集通道=7', 0x05, [0x02, 0x07]),
]

for name, cmd, data in tests:
    print(f'{frame(cmd, data):<30s} | {cmd:#04X} | {name}')
