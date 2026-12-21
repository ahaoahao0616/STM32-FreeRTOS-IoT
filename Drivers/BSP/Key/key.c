#include "stm32f4xx.h"                  // Device header
#include "FreeRTOS.h"
#include "semphr.h"
#include "delay.h"
#include<stdio.h>
extern SemaphoreHandle_t       keySem;
extern SemaphoreHandle_t       HistorySem;
uint8_t flag=0;
extern uint8_t hour;
extern uint8_t minute;
extern uint8_t start_all;

//按键0
void key_init(void)   
{
	__HAL_RCC_GPIOE_CLK_ENABLE(); 
	GPIO_InitTypeDef key0 = {0};
	key0.Pin=GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4;
	key0.Pull= GPIO_PULLUP;
	key0.Mode=GPIO_MODE_IT_FALLING;
	key0.Speed=GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(GPIOE,&key0);
	HAL_NVIC_SetPriority(EXTI4_IRQn, 6, 0);             
  HAL_NVIC_EnableIRQ(EXTI4_IRQn); 
	
	HAL_NVIC_SetPriority(EXTI2_IRQn, 6, 0);
	HAL_NVIC_EnableIRQ(EXTI2_IRQn);

	HAL_NVIC_SetPriority(EXTI3_IRQn, 6, 0);
	HAL_NVIC_EnableIRQ(EXTI3_IRQn);
	
}

void EXTI4_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_4);       
}

void EXTI2_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_2);       
}

void EXTI3_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_3);       
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    
    if (GPIO_Pin == GPIO_PIN_4)            //KEY0
    {    
						delay_ms(20);
						if(HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_4)==0)
						{
							while(HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_3)==0);
							BaseType_t woken = pdFALSE;
							xSemaphoreGiveFromISR(keySem, &woken);
							portYIELD_FROM_ISR(woken);
						}
            
    }
		
		else if(GPIO_Pin == GPIO_PIN_2)          //KEY2
		{
						delay_ms(20);     //消抖
						if(HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_2)==0)
						{
							while(HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_2)==0);    //防止连按，持续进入
								minute++;
								if(minute==60)
								{
									hour++;
									minute=0;
									if(hour==24)
									{
											hour=0;
									}
								}
								
						}
		}
		else if(GPIO_Pin == GPIO_PIN_3)         //KEY1
		{
					delay_ms(20);
						if(HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_3)==0)
						{
							while(HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_3)==0);
								BaseType_t woken = pdFALSE;
								xSemaphoreGiveFromISR(HistorySem, &woken);
								portYIELD_FROM_ISR(woken);
							printf("start:%d\r\n",start_all);
						}
		}
}

