#include "IOExp.h"
#include "usart.h"
#include "APP.h"

/* ========================== 全局变量 ========================== */
uint16_t IOExp_InputState  = 0;
uint16_t IOExp_OutputState = 0;
uint8_t  IOExp_ResponseFlag = 0;

/* ========================== 内部函数 ========================== */
static void IOExp_SendFrame(uint8_t *tx_buf, uint8_t len)
{
    uint8_t sum = 0;
    for (int i = 0; i < len - 1; i++) {
        sum += tx_buf[i];
    }
    tx_buf[len - 1] = sum;

    RE1 = 1;
    HAL_UART_Transmit(&huart1, tx_buf, len, 100);
    while (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_TC) == RESET);
    RE1 = 0;
}

/* ========================== 发送函数 ========================== */


void RS485_Send_IOExp_SetAllOutputs(uint8_t addr, uint16_t bitmap)
{
    uint8_t tx[7];
    tx[0] = 0xAA;  tx[1] = 0x07;  tx[2] = addr | 0x80;
    tx[3] = IOEXP_CMD_SET_ALL_OUTPUT;
    tx[4] = (uint8_t)(bitmap & 0xFF);
    tx[5] = (uint8_t)((bitmap >> 8) & 0xFF);
    IOExp_SendFrame(tx, 7);
}

void RS485_Send_IOExp_ReadInputs(uint8_t addr)
{
    uint8_t tx[5];
    tx[0] = 0xAA;  tx[1] = 0x05;  tx[2] = addr | 0x80;
    tx[3] = IOEXP_CMD_READ_INPUT;
    IOExp_SendFrame(tx, 5);
}

void RS485_Send_IOExp_ReadOutputs(uint8_t addr)
{
    uint8_t tx[5];
    tx[0] = 0xAA;  tx[1] = 0x05;  tx[2] = addr | 0x80;
    tx[3] = IOEXP_CMD_READ_OUTPUT;
    IOExp_SendFrame(tx, 5);
}

void RS485_Send_IOExp_QueryInfo(uint8_t addr)
{
    uint8_t tx[5];
    tx[0] = 0xAA;  tx[1] = 0x05;  tx[2] = addr | 0x80;
    tx[3] = IOEXP_CMD_QUERY_INFO;
    IOExp_SendFrame(tx, 5);
}

/* ========================== 应答解析 ========================== */
void IOExp_ParseResponse(uint8_t *rx_buf, uint8_t len)
{
    uint8_t cmd = rx_buf[3];

    switch (cmd) {
        case IOEXP_CMD_SET_OUTPUT:       // 0x0B ACK
        case IOEXP_CMD_SET_ALL_OUTPUT:   // 0x0C ACK
            IOExp_ResponseFlag |= 0x01;
            break;

        case IOEXP_CMD_READ_INPUT:       // 0x0D: 2字节输入位图
            if (len >= 7) {
                IOExp_InputState  = (uint16_t)rx_buf[4];
                IOExp_InputState |= (uint16_t)rx_buf[5] << 8;
                IOExp_ResponseFlag |= 0x02;
            }
            break;

        case IOEXP_CMD_READ_OUTPUT:      // 0x0E: 2字节输出位图
            if (len >= 7) {
                IOExp_OutputState  = (uint16_t)rx_buf[4];
                IOExp_OutputState |= (uint16_t)rx_buf[5] << 8;
                IOExp_ResponseFlag |= 0x04;
            }
            break;

        case IOEXP_CMD_QUERY_INFO:       // 0xFF: 字符串
            IOExp_ResponseFlag |= 0x08;
            break;

        default:
            break;
    }
}
