# -*- coding: utf-8 -*-
"""IO 1201 改造 —— 第 4 步：急停同时驱动加热硬切断 Y33/Y34/Y35；清理注释"""
import os, re, sys

ENC = "gbk"; ROOT = r"APP V6"

def load(rel):
    p = os.path.join(ROOT, rel)
    txt = open(p, "rb").read().decode(ENC)
    if txt.count("\r\n") != txt.count("\n"):
        sys.exit("ABORT: %s 换行混用" % rel)
    return p, txt.replace("\r\n", "\n")

def save(p, txt):
    open(p, "wb").write(txt.replace("\n", "\r\n").encode(ENC))

def sub1(txt, pat, rep, label, count=1):
    new, n = re.subn(pat, rep, txt, count=count, flags=re.M | re.S)
    if n != count:
        sys.exit("ABORT: [%s] 期望 %d 处，实际 %d" % (label, count, n))
    return new

p, t = load(r"HARDWARE\src\IO.c")

# 1) 急停也驱动 Y33/Y34/Y35 加热硬切断（与“超温停止”同一方向）
t = sub1(t,
    r"\tbool stop = false;\n\n"
    r"\tif\(PID_EN\[ch\]\)                 // 超温：实测温度 >= 设定 \+ HEAT_OT_MARGIN_C\n",
    "\tbool stop = false;\n\n"
    "\tif(E_Stop_Active() || E_Stop_Latched())\n"
    "\t{\n"
    "\t\tstop = true;                   // 急停：同时驱动该层加热硬切断输出（Y33/Y34/Y35）\n"
    "\t}\n"
    "\telse if(PID_EN[ch])            // 超温：实测温度 >= 设定 + HEAT_OT_MARGIN_C\n",
    "IO.c 急停驱动硬切断")

# 2) 注释：Radiating 头注释里的“降温口”
t = t.replace("Y06/Y07/Y10 排风机 + 降温口，随超温状态动作",
              "Y06/Y07/Y10 排风机 + Y30/Y31/Y32 风阀，随超温状态动作")

save(p, t)
print("IO.c ok")

# 3) APP.h 常量区注释补一句急停错误码
p, t = load(r"HARDWARE\inc\APP.h")
t = t.replace("SYS_ESTOP_ERR\t\t\t\t\t= 0x08,     // 新增逻辑（1201 IO）：急停（X00）",
              "SYS_ESTOP_ERR\t\t\t\t\t= 0x08,     // 新增逻辑（1201 IO）：急停（X00）；上位机需同步映射")
save(p, t)
print("APP.h ok")
print("DONE")
