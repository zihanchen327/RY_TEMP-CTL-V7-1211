# -*- coding: utf-8 -*-
"""IO 1201 改造 —— 第 3 步：修正急停锁存覆盖所有层、门锁/风阀/排风立即响应、注释与声明顺序"""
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

# 1) Get_In_IO：声明提前到函数首行（避免依赖 C99 混合声明）
t = sub1(t,
    r"\{\n\t/\* Data\[0\]：原 X20~X27（降温口限位 / 加热过载输入）在 1201 版已取消，恒返回 0 \*/\n"
    r"\t\*Data\+\+ = 0x00;\n\n"
    r"\t/\* Data\[1\]：X17\.\.X10 \*/\n"
    r"\tuint8_t Status = 0;\n",
    "{\n\tuint8_t Status = 0;\n\n"
    "\t/* Data[0]：原 X20~X27（降温口限位 / 加热过载输入）在 1201 版已取消，恒返回 0 */\n"
    "\t*Data++ = 0x00;\n\n"
    "\t/* Data[1]：X17..X10 */\n",
    "IO.c Get_In_IO 声明顺序")

# 2) 急停：Power_Fault_Stop 锁存覆盖全部通道（否则 Radiating/TIM8 仍可能开风机与风阀）
t = sub1(t,
    r"""\t\tfor\(ch = 0; ch < MAX_PID_CHANNEL; ch\+\+\)
\t\t\{
\t\t\tif\(PID_EN\[ch\]\)
\t\t\t\{
\t\t\t\t__disable_irq\(\);
\t\t\t\tPID_EN\[ch\]   = false;
\t\t\t\tPower_Fault_Stop\[ch\] = true;      // 复用掉电锁存：Radiating/门锁/TIM8 全部受约束
\t\t\t\tArea_State_Array\[ch\] = AREA_STOP;
\t\t\t\t__HAL_TIM_SET_COMPARE\(&htim8, ChannelConfig\[ch\]\.PWM_Channel, 0\);
\t\t\t\tPidCh\[ch\]\.SumError = 0\.0f;
\t\t\t\t__enable_irq\(\);

\t\t\t\tClear_Manual_Op_Lock\(ch\);
\t\t\t\tChannelConfig\[ch\]\.Superheat = false;
\t\t\t\tSet_SafeOut\(ChannelConfig\[ch\]\.SafeOut, false\);
\t\t\t\tValve_Set\(ch, 0\);
\t\t\t\}
\t\t\t// 无论该层原来是否在运行，急停期间都强制解门锁、关风阀与风机
\t\t\tSet_SafeOut\(ChannelConfig\[ch\]\.SafeOut, false\);
\t\t\tValve_Set\(ch, 0\);
\t\t\tswitch\(ch\)
\t\t\t\{
\t\t\t\tcase 0: Y00 = 0; Y06 = 0; break;
\t\t\t\tcase 1: Y02 = 0; Y07 = 0; break;
\t\t\t\tcase 2: Y04 = 0; Y10 = 0; break;
\t\t\t\tdefault: break;
\t\t\t\}
\t\t\}""",
    """\t\tfor(ch = 0; ch < MAX_PID_CHANNEL; ch++)
\t\t{
\t\t\tif(PID_EN[ch])
\t\t\t{
\t\t\t\t__disable_irq();
\t\t\t\tPID_EN[ch]   = false;
\t\t\t\tArea_State_Array[ch] = AREA_STOP;
\t\t\t\t__HAL_TIM_SET_COMPARE(&htim8, ChannelConfig[ch].PWM_Channel, 0);
\t\t\t\tPidCh[ch].SumError = 0.0f;
\t\t\t\t__enable_irq();

\t\t\t\tClear_Manual_Op_Lock(ch);
\t\t\t}
\t\t\t// 所有层统一锁存“全关”：Radiating / TIM8 / 门锁 三条路径都受约束
\t\t\tPower_Fault_Stop[ch] = true;
\t\t\tChannelConfig[ch].Superheat = false;
\t\t\tSet_SafeOut(ChannelConfig[ch].SafeOut, false);   // 解门锁，允许开门
\t\t\tValve_Set(ch, 0);                                // 关风阀
\t\t\tswitch(ch)
\t\t\t{
\t\t\t\tcase 0: Y00 = 0; Y06 = 0; break;             // 关热风机 + 排风机
\t\t\t\tcase 1: Y02 = 0; Y07 = 0; break;
\t\t\t\tcase 2: Y04 = 0; Y10 = 0; break;
\t\t\t\tdefault: break;
\t\t\t}
\t\t}""",
    "IO.c 急停锁存覆盖全部层")

# 3) Radiating：急停时立即停风阀与排风机（不等 70ms 的 Signal_Dispose 锁存）
t = sub1(t,
    r"\t\tbool superheat = ChannelConfig\[ch\]\.Superheat && Layer_Powered\(ch\) && !Power_Fault_Stop\[ch\];",
    "\t\tbool superheat = ChannelConfig[ch].Superheat && Layer_Powered(ch) && !Power_Fault_Stop[ch]\n"
    "\t\t                 && !E_Stop_Active() && !E_Stop_Latched();",
    "IO.c Radiating 急停屏蔽")

# 4) 门锁：急停按下 / 锁存期间强制解锁
t = sub1(t,
    r"\t\t\t if\(long_pressing \|\| cur_state == AREA_WAIT \|\| !Layer_Powered\(ch\) \|\| Power_Fault_Stop\[ch\]\)",
    "\t\t\t if(long_pressing || cur_state == AREA_WAIT || !Layer_Powered(ch) || Power_Fault_Stop[ch]\n"
    "\t\t\t    || E_Stop_Active() || E_Stop_Latched())",
    "IO.c 门锁急停解锁")

# 5) 注释清理
t = sub1(t, r"即开循环风机\s*$", "即开循环风机", "noop-a", 0) if False else t
t = t.replace("// 关排风与降温口请求", "// 关排风与风阀请求")
t = t.replace("Valve_Set(ch, 0);                     // 降温口开/关输出全停",
              "Valve_Set(ch, 0);                     // 风阀关闭")
t = t.replace("/* ===== 新增逻辑：信号处理改为 3 层版（加热过载 / 超温停止 / 风机过载） ===== */",
              "/* ===== 新增逻辑：信号处理改为 3 层版（急停 / 加热超温 / 风机过载 / 掉电） ===== */")
t = t.replace("// -------------------------- 2. 加热过载 / 超温停止（只停加热，风机继续） --------------------------",
              "// -------------------------- 2. 加热超温停止（只停加热，风机继续） --------------------------")
t = t.replace("/* ===== 新增逻辑：排风散热 = 排风机 + 降温口时序（3 层版） ===== */",
              "/* ===== 新增逻辑：排风散热 = 排风机 + 风阀（3 层版） ===== */")
t = t.replace(" *  控    制:Y06/Y07/Y10 排风机 + 降温口，随超温状态动作",
              " *  控    制:Y06/Y07/Y10 排风机 + Y30/Y31/Y32 风阀，随超温状态动作")
t = t.replace("// 新增逻辑：运行中掉电/烟感跳闸锁存标志", "// 新增逻辑：运行中掉电/急停锁存标志")
t = t.replace("// 新增逻辑：加热保护标志，1=该层需要强制停止加热（加热过载 / 超温），由 TIM8 中断读取",
              "// 新增逻辑：加热保护标志，1=该层需要强制停止加热（超温），由 TIM8 中断读取")

save(p, t); print("IO.c patched")

# ---------------- main.h：注释同步 ----------------
p, t = load(r"Core\Inc\main.h")
t = t.replace("/* 新增逻辑：以下输出语义按“掌锐离线老化柜上3层”重排（引脚编号未变） */",
              "/* 新增逻辑：以下输出语义按“掌锐离线老化柜上3层”重排（引脚编号未变）\n"
              "   1201 版 IO 表：Y30/Y31/Y32 = 1/2/3 层风阀；Y23/Y36/Y37（原降温口关）已取消 */")
t = t.replace("/* 新增逻辑：以下输入语义按“掌锐离线老化柜上3层”重排（引脚编号未变） */",
              "/* 新增逻辑：以下输入语义按“掌锐离线老化柜上3层”重排（引脚编号未变）\n"
              "   1201 版 IO 表：X00 = 急停；X20~X27（原降温口限位 / 加热过载）未使用，已删除定义 */")
save(p, t); print("main.h comments patched")

print("DONE")
