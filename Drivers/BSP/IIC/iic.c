#include "stm32f4xx.h"                  // Device header
#include "iic.h"
#include "delay.h"
#include <stdio.h>
#include "Usart.h"
void 	IIC_Init()
{
		__HAL_RCC_GPIOB_CLK_ENABLE();
		GPIO_InitTypeDef iic = {0};
		iic.Mode=GPIO_MODE_OUTPUT_OD;
		iic.Pin=GPIO_PIN_6|GPIO_PIN_7;
		iic.Speed=GPIO_SPEED_FREQ_VERY_HIGH;
		HAL_GPIO_Init(GPIOB, &iic);
}

void IIC_Start()
{
	SCL_HIGH();
	SDA_HIGH();
	delay_us(5);
	SDA_LOW();
	delay_us(5);
	SCL_LOW();
  delay_us(5);
}


void IIC_Stop()
{
	SCL_LOW();
	SDA_LOW();
	delay_us(5);
	SCL_HIGH();
	delay_us(5);
	SDA_HIGH();
  delay_us(5);
}

void IIC_WriteByte(uint8_t byte)
{
		uint8_t move=0x80;
		uint16_t timeout = 0;
		for(uint8_t t=0;t<8;t++)
		{
				if(byte&(move>>t))
				{
					SDA_HIGH();
				}
				else
				{
						SDA_LOW();
				}
				delay_us(2);
				SCL_HIGH();
				delay_us(2);
				SCL_LOW();
				delay_us(2);
		}
		SDA_HIGH();
		delay_us(2);
		SCL_HIGH();
		delay_us(2);
		while(SDA_READ() == 1)
		{
				timeout++;
			if (timeout > 10000)      
			{
					printf("iic,error");
					break;
			}
		}
		SCL_LOW();
		delay_us(2);
}

uint8_t IIC_ReadByte(uint8_t ack)
{
			uint8_t rev=0x00;
				SCL_LOW();
				SDA_HIGH();
				delay_us(2);
		for(uint8_t t=0;t<8;t++)
		{		
				SCL_HIGH();
				delay_us(2);
				if(SDA_READ()==1)
				{
					rev|=(0x80>>t);
				}
				SCL_LOW();
				delay_us(2);
		}
		
		if(ack==1)
		{
			SDA_HIGH();   
			delay_us(2);
		}
		else if(ack==0)
		{
			SDA_LOW();   
			delay_us(2);
		}
		SCL_HIGH();                 
    delay_us(2);
    SCL_LOW();
    delay_us(2);
		return rev;
}




void GetState()
{
	uint8_t data=0;
	uint8_t check;
	IIC_Start();
	IIC_WriteByte(0x70);
	IIC_WriteByte(0xAC);
	IIC_WriteByte(0x33);
	IIC_WriteByte(0x00);
	IIC_Stop();
	delay_ms(80);
}

void GetSensor(float *temp,float *humid)
{
	
		GetState();
		IIC_Start();
		uint8_t data=0;
		uint32_t data1=0;
		uint32_t data2=0;
		IIC_WriteByte(0x71);
		data=IIC_ReadByte(0);
		if((data&0x01)!=0)
		{
			printf("Conversion failed\r\n");
		}
	
		data1|=IIC_ReadByte(0);
		data1<<=8;
		data1|=IIC_ReadByte(0);
		data1<<=8;
		data1|=IIC_ReadByte(0);
		data2=data1&0xf;
		data1>>=4;
		*humid=data1*100.0f/1048576.0f;
		
		data2<<=8;
		data2|=IIC_ReadByte(0);
		data2<<=8;
		data2|=IIC_ReadByte(1);
		*temp=data2* 200.0f / 1048576.0f - 50.0f;
		IIC_Stop();
		//printf("temp:%.2f,humid:%.2f\r\n",*temp,*humid);
}
