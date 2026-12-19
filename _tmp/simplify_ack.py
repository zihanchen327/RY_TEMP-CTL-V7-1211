# -*- coding: utf-8 -*-
"""简化版：上报帧去掉序号；ACK 固定 AA 05 01 F8 A8，收到即停"""
import os

BASE = 'APP V6'
APP_H = os.path.join(BASE, r'HARDWARE\inc\APP.h')
APP_C = os.path.join(BASE, r'HARDWARE\src\APP.c')


def load(p):
    return open(p, 'rb').read().decode('gb18030').replace('\r\n', '\n')


def save(p, t):
    open(p, 'wb').write(t.replace('\n', '\r\n').encode('gb18030'))


def rep(t, old, new, tag=''):
    assert t.count(old) == 1, f'{tag or old[:50]}: 出现 {t.count(old)} 次'
    return t.replace(old, new)


# =====================================================================
# APP.h
# =====================================================================
t = load(APP_H)
t = rep(t, '''#define CMD_UP_BTN_STATE      0xF0    // 按键状态变化上报：AB 08 F0 | ch | 按键值 | 序号 | 校验
#define CMD_UP_DOOR_STATE     0xF1    // 关门状态变化上报：AB 09 F1 | S1 | S2 | S3 | 序号 | 校验
#define CMD_UP_ACK            0xF8    // 上位机应答：AA 06 01 F8 | 上报类型 | 序号 | 校验''',
        '''#define CMD_UP_BTN_STATE      0xF0    // 按键状态变化上报：AB 06 F0 | ch | 按键值 | 校验
#define CMD_UP_DOOR_STATE     0xF1    // 关门状态变化上报：AB 07 F1 | S1 | S2 | S3 | 校验
#define CMD_UP_ACK            0xF8    // 上位机应答：AA 05 01 F8 校验（收到即停止重发）''', tag='指令码宏')

t = rep(t, 'void Report_Ack(uint8_t type, uint8_t seq);            // 上位机应答 -> 停止重发',
        'void Report_Ack(void);                                    // 上位机应答 -> 停止重发', tag='Report_Ack 声明')
save(APP_H, t)

# =====================================================================
# APP.c
# =====================================================================
t = load(APP_C)

# 1) 结构体去掉 seq
t = rep(t, '''	uint8_t  retry;      // 已发送次数
	uint8_t  acked;      // 1=已收到应答
	uint8_t  seq;        // 本次上报序号（上位机 ACK 时原样带回）
	uint32_t last_tx;    // 上次发送时间''',
        '''	uint8_t  retry;      // 已发送次数
	uint8_t  acked;      // 1=已收到应答
	uint32_t last_tx;    // 上次发送时间''', tag='结构体 seq')

# 2) Report_Send 去掉序号
t = rep(t, '''static void Report_Send(uint8_t type, const uint8_t *data, uint8_t len, uint8_t seq)
{
	uint8_t tx[10];
	uint8_t i, sum = 0;

	tx[0] = 0xAB;
	tx[1] = (uint8_t)(len + 5);      // 头+长+指令+数据+序号+校验
	tx[2] = type;
	for(i = 0; i < len; i++)
	{
		tx[3 + i] = data[i];
	}
	tx[3 + len] = seq;               // 序号：上位机 ACK 时需原样带回
	for(i = 0; i < (uint8_t)(len + 4); i++)
	{
		sum += tx[i];
	}
	tx[4 + len] = sum;

	PC485_Send(tx, (uint8_t)(len + 5));
}''',
        '''static void Report_Send(uint8_t type, const uint8_t *data, uint8_t len)
{
	uint8_t tx[8];
	uint8_t i, sum = 0;

	tx[0] = 0xAB;
	tx[1] = (uint8_t)(len + 4);      // 头+长+指令+数据+校验
	tx[2] = type;
	for(i = 0; i < len; i++)
	{
		tx[3 + i] = data[i];
	}
	for(i = 0; i < (uint8_t)(len + 3); i++)
	{
		sum += tx[i];
	}
	tx[3 + len] = sum;

	PC485_Send(tx, (uint8_t)(len + 4));
}''', tag='Report_Send')

# 3) Report_Queue 去掉序号生成
t = rep(t, '''static void Report_Queue(uint8_t type, const uint8_t *data, uint8_t len)
{
	static uint8_t next_seq = 1;

	Report_Task.type    = type;
	Report_Task.len     = len;
	Report_Task.retry   = 0;
	Report_Task.acked   = 0;
	Report_Task.last_tx = 0;
	Report_Task.seq     = next_seq++;
	if(next_seq == 0) next_seq = 1;                 // 0 保留
	for(uint8_t i = 0; i < len && i < 3; i++)
	{
		Report_Task.data[i] = data[i];
	}
}''',
        '''static void Report_Queue(uint8_t type, const uint8_t *data, uint8_t len)
{
	Report_Task.type    = type;
	Report_Task.len     = len;
	Report_Task.retry   = 0;
	Report_Task.acked   = 0;
	Report_Task.last_tx = 0;
	for(uint8_t i = 0; i < len && i < 3; i++)
	{
		Report_Task.data[i] = data[i];
	}
}''', tag='Report_Queue')

# 4) Report_Ack 无参
t = rep(t, '''void Report_Ack(uint8_t type, uint8_t seq)
{
	// 只有类型和序号都对上，才算真的收到应答
	if((Report_Task.type != 0) && (type == Report_Task.type) && (seq == Report_Task.seq))
	{
		Report_Task.acked = 1;
		Report_Task.type  = 0;        // 已确认，结束任务
	}
}''',
        '''void Report_Ack(void)
{
	// 简化版：收到 ACK 帧即认为本次上报已被处理
	if(Report_Task.type != 0)
	{
		Report_Task.acked = 1;
		Report_Task.type  = 0;        // 已确认，结束任务
	}
}''', tag='Report_Ack')

# 5) Report_Process 发送参数
t = rep(t, 'Report_Send(Report_Task.type, Report_Task.data, Report_Task.len, Report_Task.seq);',
        'Report_Send(Report_Task.type, Report_Task.data, Report_Task.len);', tag='Report_Process 调用')

# 6) 接收端 ACK 判断
t = rep(t, '''							// 新增逻辑：ACK 帧（AA 06 01 F8 | 类型 | 序号 | 校验）直接处理，不进命令队列
							if((SYS_RX_Data[3] == CMD_UP_ACK) && (SYS_RX_Data[1] >= 7))
							{
								Report_Ack(SYS_RX_Data[4], SYS_RX_Data[5]);
								Heartbeat_Pack = 4;
							}''',
        '''							// 新增逻辑：ACK 帧（AA 05 01 F8 校验）直接处理，不进命令队列
							if(SYS_RX_Data[3] == CMD_UP_ACK)
							{
								Report_Ack();
								Heartbeat_Pack = 4;
							}''', tag='ACK 判断')

# 7) 头注释
t = rep(t, '         没应答则每 1000ms 重发一次，最多发 3 次（共 3 帧）；',
        '         上位机回 AA 05 01 F8 A8 即视为应答；没应答每 1000ms 重发，共 3 帧；', tag='注释')

save(APP_C, t)

# 校验
for p in (APP_H, APP_C):
    raw = open(p, 'rb').read()
    raw.decode('gb18030')
    body = raw.decode('gb18030').replace('\r\n', '\n')
    assert body.count('{') == body.count('}'), f'{p} 括号不平衡'
    assert 'seq' not in body.replace('sequence', ''), f'{p} 仍有 seq 残留'
print('SIMPLIFY OK')
