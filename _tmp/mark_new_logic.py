# -*- coding: utf-8 -*-
"""1) 清掉源码里原有的“新增”标记（不是本次改造加的）
   2) 给本次改造新增/改写的逻辑统一打上“新增逻辑”标记"""
import os

BASE = 'APP V6'
FILES = [
    r'Core\Inc\main.h',
    r'Core\Src\gpio.c',
    r'HARDWARE\inc\APP.h',
    r'HARDWARE\inc\PID.h',
    r'HARDWARE\inc\IO.h',
    r'HARDWARE\src\IO.c',
    r'HARDWARE\src\APP.c',
    r'HARDWARE\src\PID.c',
]

texts = {}
for rel in FILES:
    raw = open(os.path.join(BASE, rel), 'rb').read()
    try:
        texts[rel] = (raw.decode('utf-8'), 'utf-8')
    except UnicodeDecodeError:
        texts[rel] = (raw.decode('gb18030'), 'gb18030')


def rep(rel, old, new, count=1):
    t, enc = texts[rel]
    got = t.count(old)
    assert got == count, f'{rel}: 期望 {count} 处，实际 {got} 处 -> {old[:50]}'
    texts[rel] = (t.replace(old, new), enc)


# =====================================================================
# 第一步：清掉原有“新增”标记
# =====================================================================
rep(r'Core\Inc\main.h', '\r\n//新增\r\n', '\r\n', 2)
rep(r'HARDWARE\inc\APP.h', '\r\n//新增\r\n', '\r\n', 1)
rep(r'HARDWARE\inc\APP.h', '// 新增：获取4通道PID使能状态', '// 获取PID使能状态（通道数见 MAX_PID_CHANNEL）')
rep(r'HARDWARE\inc\APP.h', '// 新增串口指令：读取区域状态数组', '// 串口指令：读取区域状态数组')
rep(r'HARDWARE\inc\APP.h', '// 新增串口指令：设置测温板个数', '// 串口指令：设置测温板个数')
rep(r'HARDWARE\inc\APP.h', '//新增:烟感4异常', '//烟感4异常')
rep(r'HARDWARE\inc\APP.h', '// -------------------------- 区域状态枚举（新增） --------------------------',
    '// -------------------------- 区域状态枚举 --------------------------')
rep(r'HARDWARE\inc\APP.h', '// -------------------------- 按键参数宏（新增） --------------------------',
    '// -------------------------- 按键参数宏 --------------------------')
rep(r'HARDWARE\inc\APP.h', '// -------------------------- 新增全局变量声明 --------------------------',
    '// -------------------------- 全局变量声明 --------------------------')
rep(r'HARDWARE\inc\APP.h', 'void Update_Area_Led(uint8_t ch);  // 指示灯更新函数（新增声明）',
    'void Update_Area_Led(uint8_t ch);  // 指示灯更新函数')

rep(r'HARDWARE\inc\IO.h', '// -------------------------- 新增函数声明 --------------------------',
    '// -------------------------- 函数声明 --------------------------')

import re as _re


def drop_marker_line(rel, expect):
    t, enc = texts[rel]
    new, n = _re.subn(r'(?m)^[ \t]*//新增[ \t]*\r\n', '', t)
    assert n == expect, f'{rel}: 期望删除 {expect} 行，实际 {n} 行'
    texts[rel] = (new, enc)


drop_marker_line(r'HARDWARE\src\IO.c', 1)

rep(r'HARDWARE\src\APP.c', '//新增：滑动窗口平均算法', '//滑动窗口平均算法')
rep(r'HARDWARE\src\APP.c', '// -------------------------- 新增全局变量 --------------------------',
    '// -------------------------- 全局变量 --------------------------')
rep(r'HARDWARE\src\APP.c', '// -------------------------- 新增测温板专用的接收变量 --------------------------',
    '// -------------------------- 测温板专用的接收变量 --------------------------')
rep(r'HARDWARE\src\APP.c', '// 核心新增2（可选优化）：更新cur_state（如果需要即时生效指示灯/电磁门）',
    '// 核心优化：更新cur_state（如果需要即时生效指示灯/电磁门）')
rep(r'HARDWARE\src\APP.c', '// 新增：读取4区域状态数组', '// 读取区域状态数组')
rep(r'HARDWARE\src\APP.c', '// 新增：读取前禁用中断，防止读写冲突', '// 读取前禁用中断，防止读写冲突')
rep(r'HARDWARE\src\APP.c', '// 新增：获取3个通道的PID采集通道（从EEPROM读取PidCh中的PT100_Chan）',
    '// 获取3个通道的PID采集通道（从EEPROM读取PidCh中的PT100_Chan）')
rep(r'HARDWARE\src\APP.c', '// 新增：获取3个通道的PID使能状态', '// 获取3个通道的PID使能状态')

# =====================================================================
# 第二步：给本次改造打“新增逻辑”标记
# =====================================================================
# ---------------- main.h ----------------
rep(r'Core\Inc\main.h', '/* 通道数：掌锐离线老化柜上3层 = 1/2/3 层。',
    '/* 新增逻辑：通道数（掌锐离线老化柜上3层 = 1/2/3 层）。')
rep(r'Core\Inc\main.h', '/* 掌锐离线老化柜上3层：引脚编号不变，仅功能重新分配 */',
    '/* 新增逻辑：以下输出语义按“掌锐离线老化柜上3层”重排（引脚编号未变） */')
rep(r'Core\Inc\main.h', '/* ---------------- 输出语义别名 ---------------- */',
    '/* ---------------- 新增逻辑：输出语义别名 ---------------- */')
rep(r'Core\Inc\main.h', '/* ---------------- 降温口 / 加热保护 语义别名（方便阅读新逻辑） ---------------- */',
    '/* ---------------- 新增逻辑：降温口 / 加热保护 别名 ---------------- */')

# ---------------- APP.h ----------------
rep(r'HARDWARE\inc\APP.h', '//1层加热过载（掌锐上3层新增）', '// 新增逻辑：1层加热过载')
rep(r'HARDWARE\inc\APP.h', '\tSYS_HEAT2_ERR\t\t\t\t= 0x0B,     //2层加热过载',
    '\tSYS_HEAT2_ERR\t\t\t\t= 0x0B,     // 新增逻辑：2层加热过载')
rep(r'HARDWARE\inc\APP.h', '\tSYS_HEAT3_ERR\t\t\t\t= 0x0C,     //3层加热过载',
    '\tSYS_HEAT3_ERR\t\t\t\t= 0x0C,     // 新增逻辑：3层加热过载')
rep(r'HARDWARE\inc\APP.h', '// 掌锐离线老化柜上3层：只有 1/2/3 层（3 通道）',
    '// 新增逻辑：按键 / 指示灯 / 门锁映射，只有 1/2/3 层（3 通道）')
rep(r'HARDWARE\inc\APP.h', '// -------------------------- 降温口 / 加热保护参数 --------------------------',
    '// -------------------- 新增逻辑：降温口 / 加热保护参数 --------------------')
rep(r'HARDWARE\inc\APP.h', 'extern float CoolPoint[MAX_PID_CHANNEL]; // 每层降温温度（℃）：达到即开降温口+排风',
    'extern float CoolPoint[MAX_PID_CHANNEL]; // 新增逻辑：每层降温温度（℃），达到即开降温口+排风')

# ---------------- IO.h ----------------
rep(r'HARDWARE\inc\IO.h', 'extern bool Heat_Stop[MAX_PID_CHANNEL];  // 1=该层需要强制停止加热（加热过载/超温）',
    'extern bool Heat_Stop[MAX_PID_CHANNEL];  // 新增逻辑：1=该层需要强制停止加热（加热过载/超温）')

# ---------------- IO.c ----------------
rep(r'HARDWARE\src\IO.c', '/* ===================== 掌锐离线老化柜上3层 IO 分配 =====================',
    '/* ===================== 新增逻辑：掌锐离线老化柜上3层 IO 分配 =====================')
rep(r'HARDWARE\src\IO.c', '// 加热保护标志：1=该层需要强制停止加热（加热过载 / 超温），由 TIM8 中断读取',
    '// 新增逻辑：加热保护标志，1=该层需要强制停止加热（加热过载 / 超温），由 TIM8 中断读取')
rep(r'HARDWARE\src\IO.c', '// 内部函数前置声明', '// 新增逻辑：内部函数前置声明')
rep(r'HARDWARE\src\IO.c', 'void Set_One_IO_OUT(uint8_t Chanle,uint8_t EN)\r\n{\r\n\tswitch(Chanle)',
    'void Set_One_IO_OUT(uint8_t Chanle,uint8_t EN)\r\n{\r\n\t/* 新增逻辑：输出表按“上3层”分配重排（序号与旧版一致，含义见 main.h） */\r\n\tswitch(Chanle)')
rep(r'HARDWARE\src\IO.c', '/* ============================ 降温口控制 ============================ */',
    '/* ==================== 新增逻辑：降温口开/关时序控制 ==================== */')
rep(r'HARDWARE\src\IO.c', '/* ====================== 加热过载 / 超温停止 ====================== */',
    '/* ====================== 新增逻辑：加热过载 / 超温停止 ====================== */')
rep(r'HARDWARE\src\IO.c',
    '/***********************************************************************************************\r\n * 名    称: Signal_Dispose()',
    '/* ===== 新增逻辑：信号处理改为 3 层版（加热过载 / 超温停止 / 风机过载） ===== */\r\n'
    '/***********************************************************************************************\r\n * 名    称: Signal_Dispose()')
rep(r'HARDWARE\src\IO.c',
    '/***********************************************************************************************\r\n * 名    称: Radiating()',
    '/* ===== 新增逻辑：排风散热 = 排风机 + 降温口时序（3 层版） ===== */\r\n'
    '/***********************************************************************************************\r\n * 名    称: Radiating()')

# ---------------- APP.c ----------------
rep(r'HARDWARE\src\APP.c', '//V6.0 掌锐离线老化柜上3层：', '//V6.0（新增逻辑）掌锐离线老化柜上3层：')
rep(r'HARDWARE\src\APP.c', '}; // 降温温度（℃）', '}; // 新增逻辑：降温温度（℃）')
rep(r'HARDWARE\src\APP.c', '// **********  初始化三通道配置（用枚举常量，无编译错误）**********',
    '// **********  初始化三通道配置（新增逻辑：原 4 层改 3 层）**********')
rep(r'HARDWARE\src\APP.c', '//设置指定区域温度', '// 新增逻辑：0x07 同时设置老化温度和降温温度')
rep(r'HARDWARE\src\APP.c', '\t\t\t\tcase Get_Set_Temp:',
    '\t\t\t\t// 新增逻辑：0x0D 返回 4 字节（先老化温度、后降温温度）\r\n\t\t\t\tcase Get_Set_Temp:')
rep(r'HARDWARE\src\APP.c', '// 降温：实测温度 >= 降温温度 开降温口+排风；回落到 <= 老化温度 再关',
    '// 新增逻辑：实测温度 >= 降温温度 开降温口+排风；回落到 <= 老化温度 再关')
rep(r'HARDWARE\src\APP.c', '// 加热过载/超温：强制停止该层加热', '// 新增逻辑：加热过载/超温，强制停止该层加热')

# ---------------- PID.c ----------------
rep(r'HARDWARE\src\PID.c', '}; // 三通道独立目标温度', '}; // 新增逻辑：三通道独立目标温度')

# =====================================================================
# 写回 + 校验
# =====================================================================
for rel, (t, enc) in texts.items():
    t2 = t.replace('\r\n', '\n').replace('\n', '\r\n')
    open(os.path.join(BASE, rel), 'wb').write(t2.encode(enc))

print('--- 校验 ---')
for rel, (t, enc) in texts.items():
    body = t.replace('\r\n', '\n')
    bad = [l.strip() for l in body.splitlines() if '新增' in l and '新增逻辑' not in l]
    if bad:
        print('!! 仍有旧“新增”:', rel, bad)
    assert not bad
    assert body.count('{') == body.count('}'), f'{rel} 括号不平衡'
print('ALL OK')
