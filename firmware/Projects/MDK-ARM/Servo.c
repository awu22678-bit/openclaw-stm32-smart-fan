#include "stm32f10x.h"                  // Device header
#include "PWM.h"

void Servo_Init(void)
{
	PWM_Init();
}

void Servo_SetAngle(float Angle)
{
	PWM_SetCompare2(Angle/ 180 * 2000 +500); 
}
//CCR = Angle / 180 * 2000 + 500
//Angle / 180 * 20 + 5); ARR=200,PRE=7200,TIM_OCPolarity = TIM_OCPolarity_High则波形是反的，0度对应了高电平，舵机运行不对
//(-Angle / 180 * 100 +125);高电平时间公式       