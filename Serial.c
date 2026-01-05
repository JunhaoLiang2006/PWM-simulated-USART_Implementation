#include "stm32f10x.h"                  // Device header
#include <stdio.h>
#include <stdarg.h>

uint16_t Serial_BaudRate;
uint8_t Serial_SendByteNum;
//uint8_t Serial_SendByteFlag;
uint8_t Serial_SendByteCounter;

void Serial_Init(void)
{
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
	TIM_InternalClockConfig(TIM2);
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	TIM_TimeBaseStructInit(&TIM_TimeBaseInitStructure);
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStructure.TIM_Period = 7.2e7 / Serial_BaudRate - 1;
	TIM_TimeBaseInitStructure.TIM_Prescaler = 1 - 1;
	TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);
	
	TIM_ClearFlag(TIM2, TIM_FLAG_Update);
	TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);
	
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	
	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	NVIC_Init(&NVIC_InitStructure);
	
	TIM_Cmd(TIM2, ENABLE);
	
	GPIO_SetBits(GPIOB, GPIO_Pin_11);
}

void Serial_BaudRateConfig(uint16_t BaudRate)
{
	Serial_BaudRate = BaudRate;
}

void TIM2_IRQHandler(void)
{
//	extern uint8_t Serial_SendByteFlag;
	if(TIM_GetITStatus(TIM2, TIM_IT_Update) == SET && Serial_SendByteCounter)
	{
		if(Serial_SendByteCounter == 10) GPIO_ResetBits(GPIOB, GPIO_Pin_11);
		else if(Serial_SendByteCounter == 1) GPIO_SetBits(GPIOB, GPIO_Pin_11);
		else if(Serial_SendByteNum % 2)
		{
			GPIO_SetBits(GPIOB, GPIO_Pin_11);
			Serial_SendByteNum >>= 1;
		}
		else
		{
			GPIO_ResetBits(GPIOB, GPIO_Pin_11);
			Serial_SendByteNum >>= 1;
		}
		Serial_SendByteCounter--;
	}
	TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
}

void Serial_SendByte(uint8_t Byte)
{
	Serial_SendByteNum = Byte;
	Serial_SendByteCounter = 10;
}

void Serial_SendArray(uint8_t *Array, uint16_t Length)
{
	for(uint16_t i = 0; i < Length; i++) Serial_SendByte(*(Array + i));
}

void Serial_SendString(char *String)
{
	for(uint16_t i = 0; String[i] != 0; i++) Serial_SendByte(String[i]);
}

uint32_t Serial_Pow(uint32_t x, uint32_t y)
{
	uint32_t pow = 1;
	while(y--)
	{
		pow *= x;
	}
	return pow;
}

void Serial_SendNum(uint32_t Num, uint8_t Length)
{
	for(uint8_t i = 0 ; i < Length; i++) Serial_SendByte(Num / Serial_Pow(10, Length - 1 - i) % 10 + '0');
}


int	fputc(int ch, FILE *f)
{
	Serial_SendByte(ch);
	return ch;
}

void Serial_printf(char *format, ...)
{
	char String[100];
	va_list arg;
	va_start(arg, format);
	vsprintf(String, format, arg);
	va_end(arg);
	Serial_SendString(String);
}
