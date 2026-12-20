#include "stm32f10x.h"                 
#include "Delay.h"
#include "OLED.h"
#include "Servo.h"
#include "Key.h"
#include "Serial.h"
#include "Protocol.h"


uint8_t Cmd;
uint16_t Data;
float Angle = 90;                        
uint8_t KeyNum;
static uint8_t LastLinked = 0;

static void Angle_Apply(void)
{
	if (Angle > 180) { Angle = 180; }
	if (Angle < 0)   { Angle = 0; }
	Servo_SetAngle(Angle);
	OLED_ShowNum(2, 7, (uint32_t)Angle, 3);
	Serial_Printf("Angle=%d deg, CCR=%d\r\n",
		(uint16_t)Angle, (uint16_t)(Angle / 180 * 2000 + 500));
}

int main(void)
{
	OLED_Init();
	Servo_Init();
	Key_Init();
	Serial_Init();
	Protocol_Init();

	Servo_SetAngle(Angle);
	OLED_ShowString(1, 1, "BT:WAIT");
	OLED_ShowString(2, 1, "Angle:");
	OLED_ShowNum(2, 7, (uint32_t)Angle, 3);
	Serial_SendString("Boot OK | waiting handshake: AA 55 00 00 00 00 0D 0A\r\n");

	while (1)
	{
		if (Protocol_GetFrame(&Cmd, &Data))
		{
			switch (Cmd)
			{
				case PROTO_CMD_HANDSHAKE:                   
					OLED_ShowString(1, 1, "BT:LINK");
					break;
				case PROTO_CMD_SETANGLE:                    
					Angle = (float)Data;
					Angle_Apply();
					break;
				case PROTO_CMD_ANGLE_ADD:
					Angle += Data;
					Angle_Apply();
					break;
				case PROTO_CMD_ANGLE_SUB:
					Angle -= Data;
					Angle_Apply();
					break;
				default:
					break;
			}
			if (Protocol_IsLinked()) { OLED_ShowString(1, 1, "BT:LINK"); }
		}

		if (Protocol_GetError())                             
		{
			OLED_ShowString(1, 1, "BT:ERR ");
		}
		if (LastLinked == 1 && Protocol_IsLinked() == 0)      
		{
			OLED_ShowString(1, 1, "BT:LOST");
		}
		LastLinked = Protocol_IsLinked();

		KeyNum = Key_GetNum();                               
		if (KeyNum == 1)
		{
			Angle += 30;
			if (Angle > 180) { Angle = 0; }
			Angle_Apply();
		}
		if (KeyNum == 2)
		{
			Angle = 90;
			Angle_Apply();
		}

		Protocol_LinkTick();
		Delay_ms(10);
	}
}
