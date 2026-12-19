# -*- coding: utf-8 -*-
"""生成缺陷清单.xlsx（66→65 条，可筛选）"""
import openpyxl
from openpyxl.styles import Font, PatternFill, Alignment, Border, Side
from openpyxl.utils import get_column_letter

ROWS = [
# 编号, 工程, 等级, 模块/文件, 行号, 问题, 触发条件, 后果, 建议修复
("C-01","温控板","致命","IO.c / APP.c","IO.c:780-831,867-880,938-946",
 "面板启停键只改 Area_State_Array，从不写 PID_EN；长按停止置 AREA_STOP 后立刻把 is_stop_long_pressing 清 0",
 "老化运行中按面板停止键（短按或长按 2s）",
 "加热继续按 PID 输出、门锁仍吸合，但面板灯与 0x0F 上报已显示'停止'——操作员误判可直接开柜",
 "抽出 Region_Start/Region_Stop 与 0x08 共用；停止时先 CCR=0+HEATn_OT_STOP=1，再由 Cool_Done 解锁；长按解锁按住期间持续有效"),

("C-02","温控板","致命","IO.c / APP.c / tim.c","IO.c:248-267,279-307; APP.c:1763-1888; tim.c:87-89",
 "停机/故障路径在 70ms 任务里先断循环热风机，加热 CCR 要等 5s 周期的 TIM8 更新才清零；风机过载路径不驱动 Y33-35",
 "运行中下发 0x08 停止 / X12~14 过载 / 除心跳超时外的任何停机",
 "加热器在无循环风条件下按上一周期占空比（可达 100%）继续通电 0~5s，存在干烧/起火风险",
 "新增 Heat_Output_Disable(ch)：先 CCR=0+HEATn_OT_STOP=1，再关风机/开排风；接入所有停机与故障路径；PWM 载波建议改 100~200ms"),

("C-03","温控板","高","IO.c / APP.c","IO.c:94-129,45-85; APP.c:316-335",
 "0x01/0x02 直接写 Y 输出：降温口'开''关'两路可同时吸合；门锁不查关门限位与 Layer_Powered，写入后无纠正逻辑",
 "上位机/工装发 AA 09 01 01 FF FF FF FF sum，或同层 open/close 同时置 1",
 "换向电机两路继电器同时吸合→电源短路/触点粘连/机构损坏；门未关或未上电时门锁被强制吸合，安全联锁失效",
 "0x01/0x02 对降温口/门锁改为'请求+校验'；Set_All_IO_OUT 内强制 open&&close→0、lock&&!X0n→0、lock&&!Layer_Powered→0"),

("C-04","温控板","高","APP.c / IO.c","APP.c:1775,90-109; IO.c:51-55,938-946",
 "门锁有三个写入点、三套联锁：TIM8 每 5s 的 Set_SafeOut(true) 只查 Layer_Powered，不看关门限位也不看解锁意图",
 "门未关紧或操作员长按解锁时，PID 正在运行",
 "门未关也会吸合门锁（机械别劲/线圈冲击）；长按解锁被 5s 周期顶回，形成约 10ms 的吸合脉冲",
 "门锁只保留一个写入口 Door_Lock_Update(ch)，由 10ms 任务统一合并限位/上电/解锁意图；Set_SafeOut 改为'上锁请求'标志"),

("C-05","温控板","高","APP.c","317,328,451,620",
 "命令长度校验差 1 字节：0x01 用 bytes<8 却读 [4..7]（应<9）；0x0B 用 bytes<48 却读 [5..52]（应<54）；0x02 完全不校验长度；0x07 用 bytes<6 却读 [5][6]（应<8）",
 "上位机/干扰发出的边界长度帧",
 "0x01 的 8 字节帧会把校验和写进 Y30~Y37（4 路继电器随机动作）；0x0B 把缓冲末字节当 PID 参数写入 EEPROM",
 "统一改成 bytes < 期望总长度（或 != 期望长度），并对每条命令列出期望长度表"),

("C-06","温控板","高","APP.c","319,331,360,454,535,606,773 等",
 "非法参数只置 resp_code 后 break，switch 之后没有统一回包",
 "通道号越界、长度不足、参数非法等所有'正确拒绝'的场景",
 "上位机收不到 AB 04 03 sum，只能靠超时，无法区分'拒绝'与'无响应'",
 "把 Return_OperateState(&huart3, resp_code) 提到 switch 之后统一执行，成功路径不再单独发送"),

("C-07","温控板","高","APP.c","75,434,972-973,1113,1125",
 "TempHeartbeat[8] 只有 8 项，但 recv_addr=[2]&0x0F 可取 0~15，0x12 指令允许设 1~16 块板；清理循环也只到 8",
 "上位机把测温板数量设为 >8，且地址≥8 的板回帧",
 "越界改写紧随其后的全局区（TempBoard_Calib 等），造成校准数据错乱或随机行为",
 "TempHeartbeat 扩到 16，或把 recv_addr / Active_Board_Count 钳到 8 并在 0x12 拒绝 >8"),

("C-08","温控板","高","APP.c","690-699",
 "0xFA 进 IAP 的流程是 IAP_Write_Appbin → HAL_Delay(10) → __NVIC_SystemReset() → Return_OperateState()（不可达）",
 "上位机下发 0xFA",
 "上位机收不到成功应答，判定失败并重发；此时已进 IAP，重发帧被当升级帧解析",
 "先回包并等待 TC，再复位"),

("C-09","温控板","中","IO.c / APP.c","IO.c:509-542; APP.c:1912-1935",
 "加热过载/超温不锁存、无回差（每 70ms 重算）；SYS_Status 单字节被'加热→风机→掉电'顺序覆写，只有某层重新使能才写 SYS_OK",
 "过载瞬时抖动，或温度在阈值附近抖动",
 "加热在阈值附近反复通断；0x20 报'加热过载'但已恢复，或多故障只看到最后一个",
 "过载锁存到重新使能；超温用 SetPoint+10 停 / +5 恢复；SYS_Status 改按层×按类型的位图"),

("C-10","温控板","中","IO.c","314",
 "掉电检测要求 PID_Early==0，而 PID_Early 由 5s 中断从 2 递减→启动后约 10s 完全不检测；PID_EN=false 时也不检测",
 "下发 0x08 启动后的前 10s 内拔掉该层电源/急停",
 "该窗口内 PID_EN 保持 true、热风机吸合、CCR 不清零、无错误码、不锁存",
 "上电检测与 PID 使能/启动宽限解耦；检测到 !Layer_Powered 立即执行关加热→关风机→解门锁"),

("C-11","温控板","中","IO.c","332-338",
 "掉电/急停复用 SYS_SMOKEn_ERR(0x05~0x07)，本机没有烟感输入",
 "X15/X16/X17 掉电确认触发",
 "上位机报警文案显示'烟感异常'，与实际'掉电/急停'不符，误导维修",
 "新增 SYS_PWRn_ERR 错误码，上位机文案同步"),

("C-12","温控板","中","IO.c","430-448,474",
 "降温口 30s 到位超时只置 Damper[].fault（同方向不再重试），不写 SYS_Status、不影响加热；开/关限位同时有效时静默停输出",
 "降温口卡死/限位接线异常",
 "该层失去散热通道但仍按 PID 加热，面板与上位机均无感知",
 "新增 SYS_DMPn_ERR + 面板红灯；fault 时禁止该层再次启动"),

("C-13","温控板","中","IO.c","377-382,477-478",
 "Damper_Force_Stop 只清 state，不写 stop_tick/last_dir→500ms 换向延时被绕过",
 "掉电/Power_Fault_Stop/上电恢复后需求方向与 last_dir 相反",
 "电机仍在惯性运转时反向吸合，触点拉弧/机构冲击——正是 500ms 延时想避免的工况",
 "Force_Stop 内补 d->stop_tick = uwTick;（并保留 last_dir）"),

("C-14","温控板","中","APP.c","1902-1936",
 "心跳超时锁存 SYS_PACK_ERR 后永不复位（只有 PID 使能时写 SYS_OK）",
 "曾发生过一次 20s 通讯超时",
 "此后 0x20 一直报 0x04，即使通讯已恢复、加热已重启",
 "收到有效帧且无其它故障时 SYS_Status = SYS_OK"),

("C-15","温控板","中","APP.c / APP.h","APP.c:1488-1507; APP.h:73-74",
 "主动上报帧头 AA、UP_REPORT_MAX=1（不重发），与需求表'AB 帧头 + 无 ACK 重发 3 次/间隔 1000ms'不符；0xF8 ACK 逻辑形同虚设",
 "按键或关门状态变化时",
 "若上位机按需求表等 AB 帧头，则所有上报被丢弃，表现为'状态永远不上报'",
 "与上位机定案：帧头/重发/ACK 三者二选一；若改 AB 帧头，校验必须排除帧头"),

("C-16","温控板","中","APP.c / IO.c","APP.c:1750,1939; IO.c:612-642",
 "TIM8 ISR 内整段 __disable_irq() 跑 3 通道浮点 PID + Set_SafeOut，期间调用的 Get/Clear_Manual_Op_Lock 内部又 __enable_irq()",
 "每 5s 的 PID 中断，正好打断主循环的临界区",
 "临界区被提前打开；约 100µs 的关中断窗口对 115200 USART 有丢字节风险",
 "改用 uint32_t pm=__get_PRIMASK(); __disable_irq(); ... __set_PRIMASK(pm);；PID 移出中断或缩短临界区"),

("C-17","温控板","中","IO.c / APP.c","IO.c:26,28; APP.c:32",
 "Heat_Stop[]、Power_Fault_Stop[]、ChannelConfig[].Superheat、PID_EN[] 跨中断共享但未加 volatile，临界区写法不一致",
 "开启 -O2 或跨编译器迁移",
 "共享变量被缓存/重排，跨中断可见性不确定",
 "统一加 volatile + PRIMASK 保存恢复的临界区宏"),

("C-18","温控板","中","APP.c","1446-1473",
 "Return_DataFrame 的 DataLength 是 uint8_t：16 块板×16B=256 截断成 0；TempDataLength=DataLength+4 在 ≥252 时回绕",
 "Active_Board_Count=16 时查询 0x06 全部温度",
 "应答帧长字段为 0、数据错位",
 "形参改 uint16_t，并对 SYS_TX_Data[300] 做上界断言"),

("C-19","温控板","中","APP.c","1430,1469,1606,1707",
 "每帧应答前 HAL_Delay(10)，while(TC==RESET) 无超时；上报在 10ms 任务里同步发送",
 "上位机连续查询，或 TC 因总线冲突不置位",
 "每帧阻塞 ≥10ms，挤压 10ms/70ms 节拍；TC 卡死即死循环（工程内无 IWDG）",
 "改非阻塞发送 + 超时退出；或把保护任务提到发送之前"),

("C-20","温控板","中","APP.c","1195-1199",
 "接收中断在 RX_Receive_State != 0 时丢弃所有到达字节",
 "主循环正在发应答（含 10ms 延时）时上位机又发来下一条命令",
 "整帧丢失，上位机表现为命令无响应",
 "改环形/双缓冲；或只在'校验错待应答'的短窗口内拒收"),

("C-21","温控板","低","IO.c","583-602",
 "Key_Debounce 用引脚号索引 key_buf[16]（不区分端口），且只有 ==0xFF 才算按下；pin_idx 找不到时会到 16",
 "按住期间出现一次抖动；或传入非单 bit 引脚",
 "一次物理按压产生多次'按下'边沿→重复启停、重复上报 0xF0；key_buf[16] 越界",
 "索引改为 (port<<4)|pin；判定改'连续 N 次一致'且按住保持；加 pin_idx>=16 保护"),

("C-22","温控板","低","IO.c","70-73",
 "0x02 对逻辑号 20~23、32~39 返回'操作成功'但实际无动作（case 已注释，switch 无 default）",
 "上位机对停用通道下发 0x02",
 "ACK 与实际不符，误判硬件好坏",
 "非法/停用通道返回 RESPONSE_VoidCom"),

("C-23","温控板","低","IO.c","138-176",
 "0x03 回读字节序与 0x01 写入相反，且不含 Y24~Y27（加温通道）",
 "上位机做写后回读校验",
 "回读必然不匹配，或误判输出状态",
 "回读与写入统一字节序；补加温通道状态（读 TIM8 CCR>0）"),

("C-24","温控板","低","APP.c","234-238",
 "Test_Init 每次上电都写 ChannelConfig 到 EEPROM，且从不读回",
 "每次上电",
 "无意义写（24C16 寿命 100 万次，目前够用，但属浪费且掩盖问题）",
 "改为只在内容变化时写；或上电读回并校验"),

("C-25","温控板","低","IIC.c","338-390",
 "Write24Cxx 按 16B 拆分但不做页内对齐，当前靠 sizeof(PID_HandleTypeDef)=48 使所有偏移恰好对齐",
 "给 PID_HandleTypeDef 增加任一字段（sizeof→52）",
 "写 ChannelConfig 时在 24C16 页内回绕，覆盖 PidCh[2] 末尾 4 字节（PT100_Chan）→ 3 层采集通道被静默改为 0",
 "Write24Cxx 增加页内对齐拆分；或 static_assert(sizeof(...) % 16 == 0)"),

("C-26","温控板","低","多文件","—",
 "源码编码混用（GBK/UTF-8）；测温板部分文件仅用 \\r 换行；_tmp 留有 26 个补丁脚本，代码里大量成片注释掉的旧分支",
 "任何编辑器/版本控制/diff",
 "中文注释乱码；git diff 与行号计数错位；极易误判当前生效逻辑",
 "统一 GB2312+CRLF 或 UTF-8(BOM)；.gitattributes 固定换行；清理注释残留"),

("C-27","温控板","低","RTD_Driver.c","47-63",
 "RTD_Driver_Init() 无调用者，且它写 0x10（3线、VBIAS 关）会覆盖实际使用的 0xB3",
 "有人恢复该调用",
 "板载 PT100 配置被改坏，0x14 主板温度与负载排风失准",
 "删除该函数，或改为与实际一致的 0xB3 并在 Test_Init 中调用"),

("C-28","温控板","低","APP.c","1984-2040",
 "Get_All_Temp_To_Array 只扫 4 通道（>=4 复位）但 Temp_Array[8]/CalibOffset[8] 按 8 定义；Fault_Status[0..7] 实际是 8 个寄存器镜像而非 8 通道故障",
 "长期运行/读取 0x14",
 "数组后半永不更新（目前无害）；Fault_Status 语义误导",
 "数组改 [4] 或补齐 8 通道；Fault_Status 改为按通道的故障位"),

("C-29","温控板","低","main.h / 需求表","main.h:167",
 "两份 IO 需求表对 X00 定义冲突：旧表=3层加热过载，新表=急停；代码取'3层加热过载'",
 "实际硬件若把 X00 接成急停",
 "急停被当成'3层加热过载'，只停 3 层加热而不执行急停的全停/解锁",
 "出一张定版 IO 表并同步代码注释与文档"),

("C-30","温控板","低","HY_Temp.uvprojx","L278-279",
 "APP IROM1 Size=0x40000，0x08009000+0x40000=0x08049000，超出 256KB Flash 末端 36KB",
 "APP 镜像增长超过 220KB",
 "链接器不会报'APP 过大'，镜像会在 IAP 端被地址检查中途拒绝，表现为'升级到 90% 失败'",
 "IROM1 Size 改 0x37000"),

("T-01","测温板","致命","Application.c","12,404-421",
 "SYS_RX_Data[100] 的长度字节只判 Data>3，无上限；COMMANDDATD 按该长度无界写入，最远到 [254]",
 "总线噪声翻转长度字节、上电半帧、第三方设备发长帧",
 "越界 155B 踩坏相邻 .bss（huart2/hspi1/i2c/CalibOffset/Local_Addr）→ 随机 HardFault、温度恒 0、地址被改",
 "改为 Data>3 && Data<=sizeof(SYS_RX_Data)，并按最大合法帧 8 字节进一步收紧；写入前再断言一次"),

("T-02","测温板","高","RTD_Driver.c / Application.c","RTD_Driver.c:85,91; Application.c:290-292",
 "温度以 uint16×0.01℃ 返回：负温回绕成 655.35℃；ADC 28497~32700 截断成 0~131℃'看似正常'值；完全开路命中 adc>32700 直接返回 0.00℃",
 "探头断线/虚接、低温工况、制式错配导致读数偏大",
 "主站按假值闭环：65535 立即停加热、0℃ 触发低温保护停加热且不报警、假 131℃ 最危险（PID 正常闭环但完全错）",
 "返回改 int16_t/int32_t 并约定故障码（如 0x8000|code）；帧内增加通道状态位图；clamp 改为超出 -50~+400℃ 判故障"),

("T-03","测温板","高","main.c / Application.c / RS485.c","main.c:144; Application.c:369; RS485.c:18",
 "工程无 IWDG 初始化（喂狗语句也是注释）；两处 while(TC==RESET) 无超时",
 "USART 时钟/错误状态异常，导致 TC 不置位",
 "单板永久卡死，主站只见该路 0℃，不会自恢复，只能断电",
 "启用 IWDG（约 2s）并喂狗；所有 while 改 HAL_GetTick() 超时；Error_Handler 内复位"),

("T-04","测温板","高","Application.c","12,397,407,416",
 "SYS_UART_TimeOut 只被赋值、从不自减（工程没有 tim.c）→ 接收状态机无帧内超时；进 COMMANDDATD 后新帧头被当数据吞掉",
 "任意一帧被截断（上电半帧、插拔探头干扰、主站复位）",
 "丢若干帧甚至约 10s 数据；与 T-01 叠加成越界写",
 "用 uwTick 做 3~5 字节时间超时；COMMANDDATD 中允许遇 0xAA 且索引不符预期时重新同步"),

("T-05","测温板","高","usart.c / stm32f0xx_it.c","usart.c:88; it.c:197-207",
 "未实现 HAL_UART_ErrorCallback；却在 HAL_UART_Receive_IT 之前就手动使能 RXNE。本版 HAL 把 ORE 当 blocking error（UART_EndRxTransfer 会关 RXNEIE/EIE）",
 "上电窗口内来一帧，或强噪声下连续两字节未被读走",
 "一次 ORE 后接收永久停摆→板子'在线但永不回话'，直到断电",
 "删除手动 ENABLE_IT；实现 ErrorCallback 清标志并重挂 HAL_UART_Receive_IT，并记录错误计数"),

("T-06","测温板","高","Application.c / 24C16.c / 主站 APP.c","Application.c Send_All_Calib_HEX; 24C16.c EEPROM_Save_Calib; CTL APP.c:860-930,978,1677",
 "校准链路两端全断：测温板两个函数 0 处调用；主站 4 个 Calib 发送函数全注释；唯一存活的 0x31 解析因帧里多一个 0x11 字节而不匹配（主站把 [3]=Local_Addr 当命令码→落 default 透传到上位机总线）",
 "有人恢复校准功能时",
 "现场无法标定/无法保存；一旦启用，0x31 帧会污染上位机 485 总线",
 "统一为 AB 15 addr 31 +16B+sum（去掉 0x11，校验覆盖 [0..19]），两侧同时启用并联调；或明确删除并写'仅产线 ISP 标定'"),

("T-07","测温板","中","Application.c / 主站 APP.c","Application.c 扫描状态机; CTL APP.c:1106",
 "从站整轮扫描约 1.24s（8×155ms），主站 500ms 点名一次→每次应答 8 通道只有约 1 个新值，最老 1.24s；再叠加主站 4 点滑窗约 2s",
 "正常轮询",
 "端到端温度延迟最大约 3s，吃掉 PID 相位裕度，易振荡/超调",
 "150ms 缩到 70ms（50Hz 单次转换上限 66ms）使全轮约 600ms；或帧内带通道更新序号"),

("T-08","测温板","中","RTD_Driver.c","67-68,88,91",
 "线性化 0.385Ω/℃：200℃ 偏 +3.0℃、300℃ 偏 +9.0℃；+4.5Ω 常量补偿相当于 +11.7℃ 且方向未对原理图核实；0xB1 配置 3 线制而硬件是 2 片 4 选 1 MUX 的典型 2 线制",
 "老化温度 >150℃，或 Ron 补偿方向与实际相反",
 "系统性偏差可达 ±23℃ 量级，且与 8 通道 CalibOffset 两套补偿叠加，责任不清",
 "改 Callendar-Van Dusen 反解或分段查表；按原理图确认 +4.5Ω 的方向与量级；确认 3线/2线制式"),

("T-09","测温板","中","RTD_Driver.c","81-84",
 "MAX31865 的 MSB、LSB 分两次独立 SPI 事务读取（LSB 在 MSB 被读时锁存）",
 "下一轮转换启动的边界时刻",
 "偶发'高字节旧值 + 低字节新值'的跳变读数",
 "改为从 0x01 起一次 3 字节 burst 读"),

("T-10","测温板","中","Application.c","293-300,265-312",
 "每通道读 8 个寄存器到 Fault_Status[0..7]，把寄存器地址当成通道号，且该数组从未被发送或判断",
 "长期运行",
 "故障信息完全丢失，只保留最后一次读到的寄存器镜像",
 "删除；改为读一次 0x07 Fault 寄存器并映射到当前通道，纳入状态位图"),

("T-11","测温板","中","Application.c / main.c","Application.c:11-12; main.c:158-163",
 "RX_Receive_State、SYS_RX_Data[] 在 ISR 写、主循环读但未加 volatile；主循环处理期间到达的整帧被丢弃（每个字节都 reset+return），无队列",
 "换编译器/开 LTO；或主站提速/加重发",
 "可能'永远看不到新帧'；丢帧",
 "加 volatile + __DMB()/临界区；加 2 级帧队列"),

("T-12","测温板","中","24C16.c","3,36-38,56-69",
 "EEPROM_Save_Calib 全工程无调用（无法写标定）；默认 CalibOffset 非零（{-70,-17,62,155,-90,-30,35,115}，未标定板也加 ±1.55℃）；EEPROM_Read 只算一次器件地址，跨 256B 块会读错块",
 "产线未标定；或标定数据超过 0x00FF 起始 256B 范围",
 "校准无法落地；未标定板自带未知偏移；跨块读错",
 "默认偏移全 0 并用'魔数缺失=未标定'显式上报；开放保存入口；读操作按 256B 块拆分"),

("T-13","测温板","低","Application.c / main.c","Application.c:320,375; main.c:91-98",
 "注释与实现不符：温度帧长注释写 20（实为 21）、波特率写 15200（实为 115200）、文件头写 V3（工程为 V4/261118）",
 "后人按注释改代码",
 "极易引入 off-by-one 或改错波特率",
 "改注释"),

("T-14","测温板","低","usart.c / gpio.c / stm32f0xx_it.c","usart.c:42-55,119; gpio.c:93-96,107-111",
 "USART1 全套初始化+NVIC 使能但无业务；DRDY 的 EXTI 使能但无回调（驱动是轮询式）；C_P_IN1~4 配成上拉输入却从不读取（疑似'通道在位检测'未实现）",
 "—",
 "额外中断开销；硬件功能缺失无提示",
 "删除或注明用途；补通道在位检测或删除配置"),

("T-15","测温板","低","Application.c / main.c","Application.c:17,90-191; main.c:62-63",
 "死变量 ADC_Data/PT100_TempValue/temperature/Enable_Scan_Array；旧 RS485_Receive_Byte 状态机整段注释仍在（与 System_UART_Receiver 重复）",
 "有人取消 it.c 里那行注释",
 "变成双解析器，行为不可预期",
 "删除死代码"),

("T-16","测温板","低","RTD_Driver.c / 24C16.c","多处 HAL 调用",
 "HAL_SPI_Transmit/TransmitReceive、HAL_I2C_* 的返回值全部不检查",
 "总线异常（从设备无响应、时钟被拉低）",
 "表现为'读到 0'而不是报错，与真实 0℃ 无法区分",
 "检查返回值并纳入故障状态"),

("T-17","测温板","低","Application.c / RS485.c","Application.c:340-346,365; RS485.c:18",
 "校验只用 SUM8（1/256 漏检），无帧序号/ACK/总线静默统计；DE 拉低后多余的 HAL_Delay(2) 造成每帧 2ms 聋期；Send_All_Calib_HEX 与 RS485_Send_String 又多一次冗余 while(TC)",
 "强噪声/长总线",
 "误码漏检；2ms 内主站若发新帧会丢",
 "改 CRC16（可用硬件 CRC）；删除多余延时与冗余等待"),

("I-01","IAP","致命","usart.c","24,182-206",
 "IAP_RX_Buffer[2100]，但 DataLength 取 [2][3] 两字节（最大 65535），从不与缓冲区比较",
 "长度字段高字节被干扰（0x0807→0xFF07），或错误上位机",
 "单帧可向全局区写 65KB，覆盖 IAP_TX_Buffer/huart3/htim4 直到栈顶",
 "if (DataLength > sizeof(IAP_RX_Buffer)) 复位状态机并回 NAK；自增前再判一次"),

("I-02","IAP","致命","IAP.c","32,43,90-113",
 "DataLength-7 在 uint16 上回绕（len≤6 → 0xFFFFFFF9），IAP_Write_Appbin 对 NumToWrite 无上限检查",
 "LEN≤6 的 0xF0 帧且校验和恰好匹配（1/256），或长度字段被干扰成小值",
 "从 0x08009000+n*2048 起连续编程约 4GB，APP 区被彻底覆盖，且 HAL_FLASH_Lock() 被跳过",
 "if (DataLength < 8 || DataLength > 2055) 拒绝；NumToWrite 钳到 2048 并校验 WriteAddr+NumToWrite <= APP_END"),

("I-03","IAP","致命","IAP.c","29,66-72,204-215",
 "uint8_t TempBuffer[200]，但 Read_IAP_Flash 用 [9]（0~255）作为长度，Read_FLASH_Data 按 i+=2 写到 Data[255]",
 "上位机发 0xF3 且长度字节 >199",
 "栈溢出 56B，覆盖保存的 LR/寄存器→返回时 PC 不可控；1KB 栈直接 HardFault",
 "长度上限改 sizeof(TempBuffer)-1 且强制偶数；TempBuffer 提到 260B 静态区"),

("I-04","IAP","高","main.c / IAP.c","main.c:93; IAP.c:53-56,125",
 "标志页 0x08008800 非 0 即跳（含擦除态 0xFFFF），跳前只校验 (SP&0x2FFE0000)==0x20000000，不校验复位向量、无 CRC、无启动等待窗口、无 IWDG",
 "升级中断/掉电但标志已置 1；或 APP 首包写成功后续页丢失",
 "每次复位都跳坏 APP，APP 又跑不到'收 0xFA 回 IAP'→只能 SWD 救，可变砖",
 "APP 末尾写 {magic,len,crc32} 且最后一步写；bootloader 校验 CRC+向量表，失败留 IAP；加 1~3s 启动握手窗口"),

("I-05","IAP","高","IAP.h / IAP.uvprojx","IAP.h:21; uvprojx L278",
 "IAP 的 IROM1 = 0x08000000+0x9000，把状态标志页 0x08008800 圈进了自己的链接区，而 Set_IAP_Status 每次擦该页",
 "IAP 代码增长到 >0x8800（34KB），当前 13.7KB 未触发",
 "第一次写标志就擦掉正在运行的代码页→当场 HardFault，且该页功能永久丢失",
 "IROM1 改 0x8800；标志页迁到 Flash 最后一页，彻底消除'夹在 BL 与 APP 之间'的结构隐患"),

("I-06","IAP","高","IAP.c","99-107",
 "FLASH_WaitForLastOperation 返回值丢弃；擦除在长度校验之前；写完不回读；编程失败直接 return 跳过 HAL_FLASH_Lock()；无页 CRC",
 "擦除超时/失败（Flash 老化、VDD 偏低）、目标页非空、写保护位被置",
 "擦除失败仍继续编程→半写页；应答不回显页号→上位机误判成功；Flash 保持解锁放大其它缺陷",
 "每步判返回值；擦后回读全 0xFF；编程后回读比对；错误路径统一 goto cleanup 也 Lock"),

("I-07","IAP","高","IAP.c","128-144",
 "跳转序列不完整：不设 SCB->VTOR；__set_PRIMASK(0) 在 MSR_MSP 之前；无 __DSB/__ISB；不 DeInit USART3/TIM4",
 "跳转窗口内出现任何异常/中断",
 "用 bootloader 的向量表 + APP 的栈运行异常→进入 bootloader 的 while(1) 死循环",
 "__disable_irq → 关外设中断/DeInit → SCB->VTOR=APP_ADDR; __DSB();__ISB(); → __set_MSP → 跳转，全程保持 PRIMASK=1"),

("I-08","IAP","高","stm32f1xx_it.c / main.c","it.c:86-141; main.c:162-171; hal_conf.h:52",
 "HardFault/BusFault/UsageFault/NMI 全部 while(1)；Error_Handler 是 __disable_irq(); while(1);；工程无 IWDG",
 "任何前述缺陷导致的异常、HSE 起振失败、Flash 操作超时",
 "板子假死只能断电；若标志为 1，重启重演坏 APP，形成永久循环",
 "启用 IWDG（约 2s）并在主循环/擦写前喂狗；HardFault 改'记录+NVIC_SystemReset'"),

("I-09","IAP","中","usart.c","254-273",
 "Return_DataFrame 的 TempDataLength 是 uint8_t，DataLength≥252 时帧长回绕，IAP_TX_Buffer 写位置错、从 TempBuffer 读越界",
 "0xF3 读 Flash 长度 ≥252",
 "帧长字段错误、读到栈上数据",
 "形参改 uint16_t 并限制 DataLength<=250"),

("I-10","IAP","中","IAP.c","48-56",
 "Set_IAP_Status 按 i+=2 实际写 2 字节（小端），判断跳转却用大端 [5]<<8|[6]；NumToWrite 传 1 与写入 2 字节不一致",
 "上位机发 01 00 而非 00 01",
 "同一数据两种行为：01 00 不立即跳但下次上电跳，语义混乱",
 "统一字节序、NumToWrite 传 2，并改用 magic（如 0x5AA5）而非'非 0'"),

("I-11","IAP","中","IAP.c","66-72,204-214",
 "读 Flash 命令的地址/长度完全取自上位机，可读 bootloader 自身、可读未映射地址、奇数地址非对齐半字访问",
 "上位机/干扰给出任意地址",
 "读未映射地址触发总线错误→HardFault 死循环",
 "限制在 [APP_ADDR, APP_END)，长度≤200 且偶数、地址 2 字节对齐"),

("I-12","IAP","中","usart.c","213,240,271",
 "中断内调用含 HAL_UART_Transmit(...,200) 的发送函数；SysTick 优先级 15 无法抢占 USART3(0)→超时永不成立",
 "校验错时 TXE 因故不置位（RS485 方向脚/总线冲突）",
 "ISR 内死等，看门狗若未启用则永久假死",
 "ISR 只置标志/入队，发送放主循环"),

("I-13","IAP","中","usart.c","37,56-57",
 "uint8_t Res[1] 是初始化函数的栈局部变量却传给 HAL_UART_Receive_IT 存入 pRxBuffPtr（悬空指针）；同时 HAL_UART_IRQHandler 被注释，HAL 接收状态机永远 BUSY_RX",
 "初始化返回后 HAL 内部仍引用该地址",
 "靠'读 SR 再读 DR'的副作用清 ORE，属巧合性正确；一旦走 HAL 路径即出错",
 "删除该行（自定义 ISR 已足够），或彻底改 HAL 回调并删自定义 ISR，二者只留一套"),

("I-14","IAP","中","HY_Temp.uvprojx","L278-279",
 "APP IROM1 Size=0x40000 越界（同上 C-30）",
 "APP 镜像超过 220KB",
 "链接器不报错，升级中途被 IAP 拒绝",
 "改 0x37000"),

("I-15","IAP","中","CTL main.c","main.c:73",
 "SCB->VTOR = FLASH_BASE | 0x08009000：数值上等于 0x08009000（巧合正确），语义应为 FLASH_BASE + 0x9000；且只在 main() 设，SystemInit 不设",
 "有人改 FLASH_BASE 或把 OR 换成别的表达式",
 "向量表偏移写错→异常进错向量",
 "改为 FLASH_BASE + 0x9000，并在 SystemInit 或启动文件中设置"),

("I-16","IAP","低","IAP.c","4,62-63",
 "Read_IAP_Status 小端返回与 Set 的大端语义不对称；0xFF 只回 bootloader 编译日期，不回 APP 版本/CRC/当前页号",
 "产线核对版本",
 "上位机易误判状态；无法核对 APP 是否写全",
 "统一字节序，状态用 1 字节；增加'查询 APP 信息/CRC'命令"),

("I-17","IAP","低","usart.c","141-144",
 "只查 RXNE，不查 ORE/FE/NE，无错误计数",
 "强噪声",
 "错误帧只靠 SUM8 兜底，无诊断信息",
 "显式判 UART_FLAG_ORE/FE/NE，统计并回 NAK"),

("I-18","IAP","低","tim.c","44-46",
 "帧内字节间隔超时 5ms 偏短（2KB 帧必须连续发送）",
 "USB 转 485 驱动延迟偶发 >5ms",
 "帧中途被重置状态机，整包丢失",
 "放宽到 20~50ms，或改用 IDLE 中断判帧"),
]

HEADERS = ["编号","工程","等级","模块/文件","行号","问题","触发条件","后果","建议修复"]
WIDTHS  = [7, 8, 6, 20, 26, 62, 30, 46, 52]

FILL = {
    "致命": PatternFill("solid", fgColor="FFC7CE"),
    "高":   PatternFill("solid", fgColor="FFE699"),
    "中":   PatternFill("solid", fgColor="FFF2CC"),
    "低":   PatternFill("solid", fgColor="E2EFDA"),
}
FONT = {"致命": Font(bold=True, color="9C0006"), "高": Font(color="9C5700"),
        "中": Font(), "低": Font()}

wb = openpyxl.Workbook()
ws = wb.active
ws.title = "缺陷清单"

head_fill = PatternFill("solid", fgColor="305496")
head_font = Font(bold=True, color="FFFFFF", size=10)
thin = Side(style="thin", color="BFBFBF")
border = Border(left=thin, right=thin, top=thin, bottom=thin)

ws.append(HEADERS)
for c in range(1, len(HEADERS)+1):
    cell = ws.cell(row=1, column=c)
    cell.fill = head_fill; cell.font = head_font
    cell.alignment = Alignment(horizontal="center", vertical="center", wrap_text=True)
    cell.border = border

for r in ROWS:
    ws.append(list(r))
    row = ws.max_row
    lvl = r[2]
    for c in range(1, len(HEADERS)+1):
        cell = ws.cell(row=row, column=c)
        cell.border = border
        cell.alignment = Alignment(vertical="top", wrap_text=(c >= 4))
        if c == 3:
            cell.fill = FILL.get(lvl, PatternFill())
            cell.font = FONT.get(lvl, Font())
            cell.alignment = Alignment(horizontal="center", vertical="center")
        if c in (1, 2):
            cell.alignment = Alignment(horizontal="center", vertical="top")

for i, w in enumerate(WIDTHS, start=1):
    ws.column_dimensions[get_column_letter(i)].width = w
ws.freeze_panes = "A2"
ws.auto_filter.ref = f"A1:{get_column_letter(len(HEADERS))}{ws.max_row}"
ws.row_dimensions[1].height = 26

# ---- 统计页 ----
ws2 = wb.create_sheet("统计")
from collections import Counter
lvl_c = Counter(r[2] for r in ROWS)
proj_c = Counter(r[1] for r in ROWS)
both = Counter((r[1], r[2]) for r in ROWS)

ws2.append(["工程", "致命", "高", "中", "低", "合计"])
for c in range(1, 7):
    cell = ws2.cell(row=1, column=c)
    cell.fill = head_fill; cell.font = head_font
    cell.alignment = Alignment(horizontal="center")
for proj in ["温控板", "测温板", "IAP"]:
    ws2.append([proj] + [both.get((proj, l), 0) for l in ["致命","高","中","低"]] + [proj_c[proj]])
ws2.append(["合计"] + [lvl_c[l] for l in ["致命","高","中","低"]] + [len(ROWS)])
for row in ws2.iter_rows(min_row=2, max_row=ws2.max_row, min_col=1, max_col=6):
    for cell in row:
        cell.alignment = Alignment(horizontal="center")
        cell.border = border
ws2.cell(row=ws2.max_row, column=1).font = Font(bold=True)
for c in range(1, 7):
    ws2.cell(row=ws2.max_row, column=c).font = Font(bold=True)
for i, w in enumerate([12, 8, 8, 8, 8, 8], start=1):
    ws2.column_dimensions[get_column_letter(i)].width = w

out = r"缺陷清单.xlsx"
wb.save(out)
print("saved", out, "rows:", len(ROWS), dict(lvl_c), dict(proj_c))
