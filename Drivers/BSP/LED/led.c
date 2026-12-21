#include "stm32f4xx.h"                  // Device header
void 	LED_Init()
{
		__HAL_RCC_GPIOF_CLK_ENABLE();
		GPIO_InitTypeDef led = {0};
		led.Mode=GPIO_MODE_OUTPUT_PP ;
		led.Pin=GPIO_PIN_10|GPIO_PIN_9;
		led.Speed=GPIO_SPEED_FREQ_VERY_HIGH;
		HAL_GPIO_Init(GPIOF, &led);
		HAL_GPIO_WritePin(GPIOF, GPIO_PIN_9|GPIO_PIN_10, GPIO_PIN_SET);
}

