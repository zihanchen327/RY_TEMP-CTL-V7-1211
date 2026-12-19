#ifndef __IOEXP_H__
#define __IOEXP_H__

#include "main.h"

/* ========================== IO 扩展板命令码 ========================== */
#define IOEXP_CMD_SET_OUTPUT      0x0B    // 设置单路输出: [port(1-16)][value(0/1)]
#define IOEXP_CMD_SET_ALL_OUTPUT  0x0C    // 设置全部16路输出: [low_byte][high_byte]
#define IOEXP_CMD_READ_INPUT      0x0D    // 读取16路输入状态
#define IOEXP_CMD_READ_OUTPUT     0x0E    // 读取16路输出状态
#define IOEXP_CMD_QUERY_INFO      0xFF    // 查询模块信息

/* ========================== 全局变量 ========================== */
extern uint16_t IOExp_InputState;         // 最新读取的输入状态 (16位位图)
extern uint16_t IOExp_OutputState;        // 最新读取的输出状态 (16位位图)
extern uint8_t  IOExp_ResponseFlag;       // IO扩展板应答标志
/* ========================== 发送函数 ========================== */
void RS485_Send_IOExp_SetOutput(uint8_t addr, uint8_t port, uint8_t value);
void RS485_Send_IOExp_SetAllOutputs(uint8_t addr, uint16_t bitmap);
void RS485_Send_IOExp_ReadInputs(uint8_t addr);
void RS485_Send_IOExp_ReadOutputs(uint8_t addr);
void RS485_Send_IOExp_QueryInfo(uint8_t addr);

/* ========================== 接收处理 ========================== */
void IOExp_ParseResponse(uint8_t *rx_buf, uint8_t len);

#endif /* __IOEXP_H__ */
