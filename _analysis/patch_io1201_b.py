# -*- coding: utf-8 -*-
"""IO 1201 改造 —— 第 2 步：APP.h / APP.c（第 1 步已改完 main.h 与 IO.c）"""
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

# ---------------- APP.h ----------------
p, t = load(r"HARDWARE\inc\APP.h")

t = sub1(t, r"(\tSYS_HEAT3_ERR\t+= 0x0C,[^\n]*\n)",
         r"\1\tSYS_ESTOP_ERR\t\t\t\t\t= 0x08,     // 新增逻辑（1201 IO）：急停（X00）\n",
         "APP.h 错误码")

t = sub1(t,
    r"// -+ 新增逻辑：降温口 / 加热保护参数 -+\n"
    r"#define COOL_DEFAULT_TEMP       [^\n]*\n"
    r"#define COOL_HYST_C             [^\n]*\n"
    r"#define HEAT_OT_MARGIN_C        [^\n]*\n"
    r"#define DAMPER_TRAVEL_TIMEOUT   [^\n]*\n"
    r"#define DAMPER_REVERSE_DELAY    [^\n]*\n",
    """// -------------------- 新增逻辑：风阀 / 加热保护参数（1201 版 IO） --------------------
#define COOL_DEFAULT_TEMP       50.0f    //未下发降温温度时及上电默认的降温目标安全温度（℃）
#define COOL_HYST_C             1.0f     //降温回差（℃）：> CoolPoint+1℃开，<= CoolPoint关
#define HEAT_OT_MARGIN_C        10.0f    //加热超温停止阈值：实测温度 ≥ 设定温度 + 该值
/* 1201 版 IO 表：风阀为单路输出（Y30/Y31/Y32），原降温口的开/关双继电器、
   开/关限位、30s 到位超时、500ms 换向延时全部取消，故删除 DAMPER_* 宏。 */
""",
    "APP.h 参数段")

t = sub1(t, r"(void LED_Run\(void\);\n)",
         "void LED_Run(void);\n"
         "/* 新增逻辑（1201 IO）：急停（X00）——按下三层全停+解门锁，锁存到上位机重新使能 */\n"
         "bool E_Stop_Active(void);\n"
         "bool E_Stop_Latched(void);\n"
         "void E_Stop_Clear_Latch(void);\n",
         "APP.h 急停声明")

t = sub1(t, r"/\* 本文件中标注“新增逻辑”的段落，是“掌锐离线老化柜上3层”改造新增/改写的逻辑 \*/",
         "/* 本文件中标注“新增逻辑”的段落，是“掌锐离线老化柜上3层”改造新增/改写的逻辑 */\n"
         "/* IO 定义版本：老化柜温控板IO分配1201最新 */",
         "APP.h 版本说明")

save(p, t); print("APP.h ok")

# ---------------- APP.c ----------------
p, t = load(r"HARDWARE\src\APP.c")

t = sub1(t,
    r"\t\t\tif \(PID_EN\[ch\]\) Power_Fault_Stop\[ch\] = false;[^\n]*\n",
    "\t\t\tif (PID_EN[ch]) Power_Fault_Stop[ch] = false;   // 重新使能PID时清除掉电/烟感故障锁存\n"
    "\t\t\tif (PID_EN[ch]) E_Stop_Clear_Latch();            // 新增逻辑（1201 IO）：重新使能同时解除急停锁存\n",
    "APP.c 0x08 清急停锁存")

t = sub1(t, r"//V6\.0（新增逻辑）掌锐离线老化柜上3层：[^\n]*",
         "//V6.1（1201 IO）掌锐离线老化柜上3层：X00=急停；X20~X27 取消；Y30~Y32 改单路风阀（原降温口开/关+限位取消）",
         "APP.c 版本注释")

save(p, t); print("APP.c ok")
print("DONE")
