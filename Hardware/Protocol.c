#include "stm32f10x.h"
#include "Protocol.h"
#include "Serial.h"


typedef enum
{
	S_HEAD1 = 0, S_HEAD2, S_CMD, S_D1, S_D0, S_SUM, S_TAIL1, S_TAIL2
} ParseState;

static ParseState State;
static uint8_t  Buf[8];
static uint8_t  Idx;
static volatile uint8_t FrameReady;      
static uint8_t  FrameCmd;
static uint16_t FrameData;
static volatile uint8_t ErrFlag;         
static uint8_t  Linked;                  
static uint16_t Tick;

void Protocol_Init(void)
{
	State = S_HEAD1;
	Idx = 0;
	FrameReady = 0;
	ErrFlag = 0;
	Linked = 0;
	Tick = 0;
}

static void ParseReset(uint8_t Byte)
{
	State = (Byte == 0xAA) ? S_HEAD2 : S_HEAD1;
	Idx = 0;
	ErrFlag = 1;
}

static void ParseFinish(void)
{
	uint8_t Cmd = Buf[2];
	uint16_t Data = ((uint16_t)Buf[3] << 8) | Buf[4];
	uint8_t Sum = (uint8_t)(Buf[2] + Buf[3] + Buf[4]);

	if (Sum != Buf[5])
	{
		ParseReset(0x00);
		return;
	}
	if (Cmd == PROTO_CMD_SETANGLE && Data > 180)
	{
		ParseReset(0x00);
		return;
	}
	if (Cmd != PROTO_CMD_HANDSHAKE && Cmd != PROTO_CMD_SETANGLE &&
		Cmd != PROTO_CMD_ANGLE_ADD && Cmd != PROTO_CMD_ANGLE_SUB &&
		Cmd != PROTO_CMD_HEARTBEAT)
	{
		ParseReset(0x00);
		return;
	}
	if (Cmd != PROTO_CMD_HANDSHAKE && Linked == 0)
	{
		ParseReset(0x00);
		Serial_SendString("ERR: not linked, send handshake first\r\n");
		return;
	}

	Tick = 0;
	if (Cmd == PROTO_CMD_HANDSHAKE)
	{
		Linked = 1;
		Serial_SendString("LINK OK, handshake done\r\n");
	}
	Protocol_SendAck(Cmd, Data);          

	if (Cmd != PROTO_CMD_HEARTBEAT)       
	{
		FrameCmd = Cmd;
		FrameData = Data;
		FrameReady = 1;
	}
	State = S_HEAD1;
	Idx = 0;
}

void Protocol_ParseByte(uint8_t Byte)
{
	switch (State)
	{
		case S_HEAD1:
			if (Byte == 0xAA) { Buf[0] = Byte; State = S_HEAD2; }
			break;
		case S_HEAD2:
			if (Byte == 0x55) { Buf[1] = Byte; Idx = 2; State = S_CMD; }
			else { ParseReset(Byte); }
			break;
		case S_CMD:
			Buf[Idx++] = Byte; State = S_D1; break;
		case S_D1:
			Buf[Idx++] = Byte; State = S_D0; break;
		case S_D0:
			Buf[Idx++] = Byte; State = S_SUM; break;
		case S_SUM:
			Buf[Idx++] = Byte; State = S_TAIL1; break;
		case S_TAIL1:
			if (Byte == 0x0D) { Buf[Idx++] = Byte; State = S_TAIL2; }
			else { ParseReset(Byte); }
			break;
		case S_TAIL2:
			if (Byte == 0x0A) { Buf[Idx++] = Byte; ParseFinish(); }
			else { ParseReset(Byte); }
			break;
		default:
			State = S_HEAD1; Idx = 0; break;
	}
}

uint8_t Protocol_GetFrame(uint8_t *Cmd, uint16_t *Data)
{
	if (FrameReady)
	{
		*Cmd = FrameCmd;
		*Data = FrameData;
		FrameReady = 0;
		return 1;
	}
	return 0;
}

uint8_t Protocol_GetError(void)
{
	uint8_t Temp = ErrFlag;
	ErrFlag = 0;
	return Temp;
}

uint8_t Protocol_IsLinked(void)
{
	return Linked;
}

void Protocol_LinkTick(void)
{
#if PROTO_LINK_TIMEOUT > 0
	if (Linked)
	{
		Tick++;
		if (Tick > PROTO_LINK_TIMEOUT)
		{
			Linked = 0;
			Tick = 0;
			ErrFlag = 1;
			Serial_SendString("ERR: link lost\r\n");
		}
	}
#endif
}

void Protocol_SendAck(uint8_t Cmd, uint16_t Data)
{
	uint8_t Ack[8];
	Ack[0] = 0xAA;
	Ack[1] = 0x55;
	Ack[2] = 0x7F;
	Ack[3] = Cmd;
	Ack[4] = (uint8_t)Data;
	Ack[5] = (uint8_t)(Ack[2] + Ack[3] + Ack[4]);
	Ack[6] = 0x0D;
	Ack[7] = 0x0A;
	Serial_SendArray(Ack, 8);
}
