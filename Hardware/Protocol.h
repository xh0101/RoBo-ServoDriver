#ifndef __PROTOCOL_H
#define __PROTOCOL_H

#include "stm32f10x.h"

/* ---- 遥控协议：固定 8 字节帧 ----
 * AA 55 | CMD | D1 | D0 | SUM | 0D 0A
 * SUM = (CMD + D1 + D0) & 0xFF，D1/D0 组成 16 位大端数据
 * 应答帧（同构 8 字节）：AA 55 7F 原CMD 角度 SUM 0D 0A
 */
#define PROTO_CMD_HANDSHAKE   0x00   /* 对频/握手（配对成功后必须先发） */
#define PROTO_CMD_SETANGLE    0x01   /* 设置舵机绝对角度，Data = 0~180 */
#define PROTO_CMD_ANGLE_ADD   0x02   /* 角度 +Data */
#define PROTO_CMD_ANGLE_SUB   0x03   /* 角度 -Data */
#define PROTO_CMD_HEARTBEAT   0x10   /* 心跳，Data 任意 */

/* 0 = 关闭链路超时（手机APP手动发指令时推荐）
 * 300 = 3 秒无有效帧判定断链，配合上位机 0.5 秒心跳使用 */
#define PROTO_LINK_TIMEOUT    0

void Protocol_Init(void);
void Protocol_ParseByte(uint8_t Byte);                          /* 在串口中断里调用 */
uint8_t Protocol_GetFrame(uint8_t *Cmd, uint16_t *Data);        /* 主循环取解包结果 */
uint8_t Protocol_GetError(void);                                /* 取错误标志并清除 */
uint8_t Protocol_IsLinked(void);
void Protocol_LinkTick(void);                                   /* 主循环每 10ms 调用一次 */
void Protocol_SendAck(uint8_t Cmd, uint16_t Data);

#endif
