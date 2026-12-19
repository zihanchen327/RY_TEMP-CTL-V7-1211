# -*- coding: utf-8 -*-
"""
按《老化柜温控板IO分配1201最新.xlsx》改造 V6 固件：
  X00  : 3层加热过载 -> 急停
  X20~X27 : 全部取消（降温口限位 / 加热过载输入）
  Y23,Y36,Y37 : 取消（降温口"关"输出）
  Y30/Y31/Y32 : 降温口开 -> 风阀（单路，无限位、无换向、无超时）
  Y33/Y34/Y35 : 1/2/3 层加热超温停止（保留，仅由实测温度触发）
读写均为 GBK + CRLF，保持原编码。
"""
import io, os, re, sys

ENC = "gbk"
ROOT = r"APP V6"

def load(rel):
    p = os.path.join(ROOT, rel)
    raw = open(p, "rb").read()
    txt = raw.decode(ENC)
    crlf = txt.count("\r\n")
    lf = txt.count("\n")
    if crlf != lf:
        sys.exit("ABORT: %s 混用换行（CRLF=%d, LF=%d）" % (rel, crlf, lf))
    return p, txt.replace("\r\n", "\n")

def save(p, txt):
    open(p, "wb").write(txt.replace("\n", "\r\n").encode(ENC))

def sub1(txt, pat, rep, label, count=1):
    new, n = re.subn(pat, rep, txt, count=count, flags=re.M | re.S)
    if n != count:
        sys.exit("ABORT: [%s] 期望 %d 处匹配，实际 %d" % (label, count, n))
    return new

def drop(txt, pat, label, count=1):
    return sub1(txt, pat, "", label, count)

log = []

# =====================================================================
# 1. main.h
# =====================================================================
p, t = load(r"Core\Inc\main.h")

t = sub1(t,
    r"^([ \t]*#define[ \t]+X00[ \t]+!PEin\(4\)[ \t]*)//3层加热过载",
    r"\1//急停（按下=1，锁存到上位机重新下发 0x08）",
    "main.h X00 -> 急停")

# 删除 X20~X27（X20 单行 + X21~X27 连续行，原文为独立 8 行）
t = drop(t, r"^[ \t]*#define[ \t]+X20[ \t]+!PBin\(1\)[^\n]*\n"
            r"(?:[ \t]*#define[ \t]+X2[1-7][ \t]+!P[BE]in\([0-9]+\)[^\n]*\n)+",
         "main.h 删除 X20~X27")

# 删除 Y23（3层降温口关）
t = drop(t, r"^[ \t]*#define[ \t]+Y23[ \t]+PCout\(10\)[^\n]*\n", "main.h 删除 Y23")
# 删除 Y36 / Y37（1/2层降温口关）
t = drop(t, r"^[ \t]*#define[ \t]+Y3[67][ \t]+PBout\(1[23]\)[^\n]*\n", "main.h 删除 Y36/Y37", 2)

# Y30/Y31/Y32 语义：降温口开 -> 风阀
t = sub1(t, r"^([ \t]*#define[ \t]+Y30[^\n]*?)//1层降温口开[ \t]*$", r"\1//1层风阀", "main.h Y30")
t = sub1(t, r"^([ \t]*#define[ \t]+Y31[^\n]*?)//2层降温口开[ \t]*$", r"\1//2层风阀", "main.h Y31")
t = sub1(t, r"^([ \t]*#define[ \t]+Y32[^\n]*?)//3层降温口开[ \t]*$", r"\1//3层风阀", "main.h Y32")

# 输出别名：DMPn_OPEN_OUT -> VALVEn_OUT；删除 DMPn_CLOSE_OUT
t = sub1(t, r"^([ \t]*#define[ \t]+)DMP1_OPEN_OUT([^\n]*?)//1层降温口开[ \t]*$",
         r"\1VALVE1_OUT\2//1层风阀", "main.h VALVE1")
t = sub1(t, r"^([ \t]*#define[ \t]+)DMP2_OPEN_OUT([^\n]*?)//2层降温口开[ \t]*$",
         r"\1VALVE2_OUT\2//2层风阀", "main.h VALVE2")
t = sub1(t, r"^([ \t]*#define[ \t]+)DMP3_OPEN_OUT([^\n]*?)//3层降温口开[ \t]*$",
         r"\1VALVE3_OUT\2//3层风阀", "main.h VALVE3")
t = drop(t, r"^[ \t]*#define[ \t]+DMP[123]_CLOSE_OUT[^\n]*\n", "main.h 删除 DMPn_CLOSE_OUT", 3)

# 输入别名：删除降温口限位，加热过载 -> 急停
t = sub1(t, r"/\* -+ 新增逻辑：降温口 / 加热保护 别名 -+ \*/",
            "/* ---------------- 新增逻辑：急停 / 加热保护 别名 ---------------- */",
            "main.h 别名段注释")
t = drop(t, r"^[ \t]*#define[ \t]+DMP[123]_(?:OPEN|CLOSE)_LIM[^\n]*\n", "main.h 删除 DMPn_*_LIM", 6)
t = drop(t, r"^[ \t]*#define[ \t]+HEAT[123]_OL[^\n]*\n", "main.h 删除 HEATn_OL", 3)
t = sub1(t, r"(/\* -+ 新增逻辑：急停 / 加热保护 别名 -+ \*/\n)",
            r"\1#define\t\tE_STOP_INPUT\tX00\t\t\t//急停输入（1=急停按下）\n",
            "main.h 新增 E_STOP_INPUT")

# 顶部说明
t = sub1(t, r"^/\* 本文件中标注“新增逻辑”的段落，是“掌锐离线老化柜上3层”改造新增/改写的逻辑 \*/$",
            "/* 本文件中标注“新增逻辑”的段落，是“掌锐离线老化柜上3层”改造新增/改写的逻辑 */\n"
            "/* IO 定义版本：老化柜温控板IO分配1201最新（X00=急停，X20~X27 未使用，Y30~Y32=风阀） */",
            "main.h 版本说明")

save(p, t); log.append("main.h  ok")

# =====================================================================
# 2. IO.c
# =====================================================================
p, t = load(r"HARDWARE\src\IO.c")

# 2.1 头部 IO 分配说明
old_head = re.search(r"/\* =+ 新增逻辑：掌锐离线老化柜上3层 IO 分配 =+\n.*?\* =+ \*/", t, re.S)
if not old_head:
    sys.exit("ABORT: IO.c 头部注释块未找到")
new_head = """/* ===================== 新增逻辑：掌锐离线老化柜上3层 IO 分配 =====================
 * 版本：老化柜温控板IO分配1201最新
 * 输入：X00 急停                      输出：Y00/Y02/Y04 1/2/3层热风机
 *       X01/X02 1层启动/停止                 Y01/Y03/Y05 1/2/3层门锁
 *       X03/X04 2层启动/停止                 Y06/Y07/Y10 1/2/3层排风机
 *       X05/X06 3层启动/停止                 Y11/Y12/Y13 1/2/3层启动灯
 *       X07/X10/X11 1/2/3层关门限位          Y20/Y21/Y22 1/2/3层停止灯
 *       X12/X13/X14 1/2/3层热风机过载        Y25/Y26/Y27 3/2/1层加温（TIM8 PWM）
 *       X15/X16/X17 1/2/3层已上电            Y30/Y31/Y32 1/2/3层风阀
 *       X20~X27 未使用                       Y33/Y34/Y35 1/2/3层加热超温停止
 *                                            Y14/Y15/Y16 绿/黄/红灯
 *                                            Y17 负载排风机
 * 注：原“降温口开/关双继电器 + 开/关限位 + 换向延时”方案已按 1201 版 IO 表取消，
 *     Y30/Y31/Y32 改为单路风阀输出（无限位、无换向、无 30s 到位超时）。
 * ====================================================================== */"""
t = t[:old_head.start()] + new_head + t[old_head.end():]

# 2.2 前置声明
t = sub1(t,
    r"static void Damper_Process\(uint8_t ch\);\n"
    r"static void Damper_Force_Stop\(uint8_t ch\);\n"
    r"static void Heat_Protect_Process\(uint8_t ch\);",
    "static void Valve_Set(uint8_t ch, uint8_t on);\n"
    "static void Heat_Protect_Process(uint8_t ch);",
    "IO.c 前置声明")

# 2.3 Set_One_IO_OUT：删除 Y23 / Y36 / Y37 分支，24~26 注释改风阀
t = drop(t, r"^[ \t]*case 19:[^\n]*Y23[^\n]*\n", "IO.c 删除 case 19(Y23)")
t = drop(t, r"^[ \t]*case 3[01]:[^\n]*Y3[67][^\n]*\n", "IO.c 删除 case30/31", 2)
t = sub1(t, r"^([ \t]*case 24:[^\n]*?)//1层降温口开[ \t]*$", r"\1//1层风阀", "IO.c case24")
t = sub1(t, r"^([ \t]*case 25:[^\n]*?)//2层降温口开[ \t]*$", r"\1//2层风阀", "IO.c case25")
t = sub1(t, r"^([ \t]*case 26:[^\n]*?)//3层降温口开[ \t]*$", r"\1//3层风阀", "IO.c case26")

# 2.4 Set_All_IO_OUT：不再驱动 Y23 / Y36 / Y37
t = drop(t, r"^[ \t]*Y23[ \t]*=[^\n]*OUT_EN[^\n]*\n", "IO.c SetAll Y23")
t = drop(t, r"^[ \t]*Y3[67][ \t]*=[^\n]*OUT_EN[^\n]*\n", "IO.c SetAll Y36/Y37", 2)

# 2.5 Get_Out_IO：去掉 Y37/Y36/Y23 位
t = sub1(t,
    r"^[ \t]*Status[ \t]*=[ \t]*Read_Y37<<7;\n"
    r"[ \t]*Status \+= Read_Y36<<6;\n"
    r"[ \t]*Status \+= Read_Y35<<5;",
    "\tStatus  = Read_Y35<<5;", "IO.c GetOut byte0")
t = drop(t, r"^[ \t]*Status \+= Read_Y23<<3;\n", "IO.c GetOut Y23")

# 2.6 Get_In_IO：X20~X27 未接，第一字节恒 0；X00 改急停
old = re.search(r"/\* ===== 新增逻辑：输入位图含义按“上3层”更新（位序不变） ===== \*/\n"
                r"void Get_In_IO\(uint8_t\* Data\)\n\{.*?\n\}", t, re.S)
if not old:
    sys.exit("ABORT: IO.c Get_In_IO 未找到")
new_getin = """/* ===== 新增逻辑：输入位图含义按 1201 版 IO 表更新（X20~X27 未使用） ===== */
void Get_In_IO(uint8_t* Data)
{
	/* Data[0]：原 X20~X27（降温口限位 / 加热过载输入）在 1201 版已取消，恒返回 0 */
	*Data++ = 0x00;

	/* Data[1]：X17..X10 */
	uint8_t Status = 0;
	Status = X17<<7;	//X17 3层已上电
	Status += X16<<6;	//X16 2层已上电
	Status += X15<<5;	//X15 1层已上电
	Status += X14<<4;	//X14 3层热风机过载
	Status += X13<<3;	//X13 2层热风机过载
	Status += X12<<2;	//X12 1层热风机过载
	Status += X11<<1;	//X11 3层关门限位
	Status += X10;		//X10 2层关门限位
	*Data++ = Status;

	/* Data[2]：X07..X00 */
	Status = X07 <<7;	//X07 1层关门限位
	Status += X06 <<6;	//X06 3层停止
	Status += X05 <<5;	//X05 3层启动
	Status += X04 <<4;	//X04 2层停止
	Status += X03 <<3;	//X03 2层启动
	Status += X02 <<2;	//X02 1层停止
	Status += X01 <<1;	//X01 1层启动
	Status += X00;		//X00 急停（1=急停按下）
	*Data = Status;
}"""
t = t[:old.start()] + new_getin + t[old.end():]

# 2.7 降温口状态机 -> 单路风阀
old = re.search(r"/\* ==================== 新增逻辑：降温口开/关时序控制 ==================== \*/.*?"
                r"static void Damper_Process\(uint8_t ch\)\n\{.*?\n\}\n", t, re.S)
if not old:
    sys.exit("ABORT: IO.c 降温口状态机未找到")
new_valve = """/* ==================== 新增逻辑：风阀输出（1201 版 IO 表） ==================== */
/* 每层风阀只有一路输出（Y30/Y31/Y32），没有“关”输出、没有开/关限位，
   因此不需要换向互锁、500ms 换向延时和 30s 到位超时，直接跟随 Superheat 请求。 */
static void Valve_Set(uint8_t ch, uint8_t on)
{
	switch(ch)
	{
		case 0: VALVE1_OUT = (on != 0); break;
		case 1: VALVE2_OUT = (on != 0); break;
		case 2: VALVE3_OUT = (on != 0); break;
		default: break;
	}
}
"""
t = t[:old.start()] + new_valve + t[old.end():]

# 2.8 加热保护：删除加热过载输入，只保留实测超温
old = re.search(r"/\* ====================== 新增逻辑：加热过载 / 超温停止 ====================== \*/.*?"
                r"static void Heat_Protect_Process\(uint8_t ch\)\n\{.*?\n\}\n", t, re.S)
if not old:
    sys.exit("ABORT: IO.c 加热保护段未找到")
new_heat = """/* ====================== 新增逻辑：加热超温停止 ====================== */
/* 1201 版 IO 表取消了加热过载输入（原 X26/X27/X00），因此加热保护只剩
   “实测温度 >= 设定温度 + HEAT_OT_MARGIN_C”这一条判据。 */
static float Heat_Layer_Temp(uint8_t ch)
{
	uint8_t idx = PidCh[ch].PT100_Chan;

	if(idx >= PT100_MAX_CHANNEL) return -1.0f;   // 采集通道非法
	return (float)TempValue_Avg[idx] / 100.0f;
}

/* 加热超温停止输出 + 强制停加热标志（风机照常运行） */
static void Heat_Protect_Process(uint8_t ch)
{
	bool stop = false;

	if(PID_EN[ch])                 // 超温：实测温度 >= 设定 + HEAT_OT_MARGIN_C
	{
		float t = Heat_Layer_Temp(ch);
		if((t >= 0.0f) && (t >= (SetPoint[ch] + HEAT_OT_MARGIN_C)))
		{
			stop = true;
		}
	}

	Heat_Stop[ch] = stop;

	switch(ch)
	{
		case 0: HEAT1_OT_STOP = stop; break;
		case 1: HEAT2_OT_STOP = stop; break;
		case 2: HEAT3_OT_STOP = stop; break;
		default: break;
	}
}
"""
t = t[:old.start()] + new_heat + t[old.end():]

# 2.9 Radiating：风阀跟随 Superheat
t = sub1(t,
    r"[ \t]*// 降温口：超温时开、恢复后关（带限位与时序保护）\n[ \t]*Damper_Process\(ch\);",
    "\t\t// 风阀：超温时开、恢复后关（单路输出，无换向/限位/超时）\n\t\tValve_Set(ch, superheat);",
    "IO.c Radiating 风阀")

# 2.10 Signal_Dispose 中的 Damper_Force_Stop
t = sub1(t, r"Damper_Force_Stop\(ch\);", "Valve_Set(ch, 0);", "IO.c 掉电分支风阀")

save(p, t); log.append("IO.c 部分1 ok")

# =====================================================================
# 3. IO.c：急停锁存 + Signal_Dispose 急停分支
# =====================================================================
p, t = load(r"HARDWARE\src\IO.c")

# 3.1 状态量
t = sub1(t,
    r"(// 新增逻辑：运行中掉电/烟感跳闸锁存标志（1=全关停机\+解门锁，直到下次重新启动PID清除）\n"
    r"bool Power_Fault_Stop\[MAX_PID_CHANNEL\] = \{false, false, false\};\n)",
    r"\1"
    "\n// 新增逻辑（1201 版 IO）：急停锁存。急停按下 -> 三层全停 + 解门锁，\n"
    "// 松开后仍保持锁存，必须由上位机重新下发 0x08 使能才复位（与掉电锁存同规则）。\n"
    "static bool e_stop_latched = false;\n",
    "IO.c 急停状态量")

# 3.2 急停接口函数（放在手动锁函数之前）
t = sub1(t,
    r"(// 手动操作锁（每层一个，标记是否由按键手动设置状态）\n)",
    """/* ===== 新增逻辑（1201 版 IO）：急停接口 ===== */
bool E_Stop_Active(void)   { return (E_STOP_INPUT != 0); }   // 1=急停按下
bool E_Stop_Latched(void)  { return e_stop_latched; }
void E_Stop_Clear_Latch(void) { e_stop_latched = false; }    // 上位机重新使能时调用

\1""",
    "IO.c 急停接口")

# 3.3 Signal_Dispose 开头插入急停处理
t = sub1(t,
    r"(void Signal_Dispose\(\)\n\{\n[ \t]*static bool pid_last_status\[MAX_PID_CHANNEL\] = \{false, false, false\};\n"
    r"[ \t]*uint8_t ch = 0;\n)",
    r"""\1
	// ---------- 0. 急停（X00）：三层全停 + 解门锁，锁存到上位机重新使能 ----------
	if(E_Stop_Active()) e_stop_latched = true;
	if(e_stop_latched)
	{
		for(ch = 0; ch < MAX_PID_CHANNEL; ch++)
		{
			if(PID_EN[ch])
			{
				__disable_irq();
				PID_EN[ch]   = false;
				Power_Fault_Stop[ch] = true;      // 复用掉电锁存：Radiating/门锁/TIM8 全部受约束
				Area_State_Array[ch] = AREA_STOP;
				__HAL_TIM_SET_COMPARE(&htim8, ChannelConfig[ch].PWM_Channel, 0);
				PidCh[ch].SumError = 0.0f;
				__enable_irq();

				Clear_Manual_Op_Lock(ch);
				ChannelConfig[ch].Superheat = false;
				Set_SafeOut(ChannelConfig[ch].SafeOut, false);
				Valve_Set(ch, 0);
			}
			// 无论该层原来是否在运行，急停期间都强制解门锁、关风阀与风机
			Set_SafeOut(ChannelConfig[ch].SafeOut, false);
			Valve_Set(ch, 0);
			switch(ch)
			{
				case 0: Y00 = 0; Y06 = 0; break;
				case 1: Y02 = 0; Y07 = 0; break;
				case 2: Y04 = 0; Y10 = 0; break;
				default: break;
			}
		}
		SYS_Status = SYS_ESTOP_ERR;
	}

""",
    "IO.c 急停处理")

save(p, t); log.append("IO.c 部分2 ok")

# =====================================================================
# 4. APP.h
# =====================================================================
p, t = load(r"HARDWARE\inc\APP.h")

t = sub1(t,
    r"(\tSYS_HEAT3_ERR\t+= 0x0C,[^\n]*\n)",
    r"\1\tSYS_ESTOP_ERR\t\t\t\t\t= 0x08,     // 新增逻辑（1201 IO）：急停（X00）\n",
    "APP.h 急停错误码")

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

t = sub1(t,
    r"(void Clear_Manual_Op_Lock\(uint8_t ch\);)",
    "void Clear_Manual_Op_Lock(uint8_t ch);\n"
    "/* 新增逻辑（1201 IO）：急停（X00）——按下三层全停+解门锁，锁存到上位机重新使能 */\n"
    "bool E_Stop_Active(void);\n"
    "bool E_Stop_Latched(void);\n"
    "void E_Stop_Clear_Latch(void);",
    "APP.h 急停声明")

# 顶层版本说明
t = sub1(t,
    r"/\* 本文件中标注“新增逻辑”的段落，是“掌锐离线老化柜上3层”改造新增/改写的逻辑 \*/",
    "/* 本文件中标注“新增逻辑”的段落，是“掌锐离线老化柜上3层”改造新增/改写的逻辑 */\n"
    "/* IO 定义版本：老化柜温控板IO分配1201最新 */",
    "APP.h 版本说明")

save(p, t); log.append("APP.h ok")

# =====================================================================
# 5. APP.c：0x08 使能时清急停锁存
# =====================================================================
p, t = load(r"HARDWARE\src\APP.c")

t = sub1(t,
    r"(\t\t\tif \(PID_EN\[ch\]\) Power_Fault_Stop\[ch\] = false;[^\n]*\n)",
    "\t\t\tif (PID_EN[ch]) Power_Fault_Stop[ch] = false; // 重新使能PID时清除掉电/烟感故障锁存\n"
    "\t\t\tif (PID_EN[ch]) E_Stop_Clear_Latch();          // 新增逻辑（1201 IO）：重新使能同时解除急停锁存\n",
    "APP.c 0x08 清急停锁存")

t = sub1(t,
    r"//V6\.0（新增逻辑）掌锐离线老化柜上3层：[^\n]*",
    "//V6.1（1201 IO）掌锐离线老化柜上3层：X00=急停；X20~X27 取消；Y30~Y32 改单路风阀（原降温口开/关+限位取消）",
    "APP.c 版本注释")

save(p, t); log.append("APP.c ok")

print("ALL PATCHED")
for l in log: print("  -", l)
