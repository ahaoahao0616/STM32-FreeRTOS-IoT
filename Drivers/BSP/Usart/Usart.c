#include "stm32f4xx.h"                  // Device header
#include <stdio.h>
#include "FreeRTOS.h"
#include "queue.h"

UART_HandleTypeDef              huart1;
UART_HandleTypeDef              huart3;
uint8_t                         Rxbuff;
uint8_t                         esp_buff;
QueueHandle_t            UsartQueue; 
QueueHandle_t            EspQueue; 
/* USART1 初始化：115200 8N1 */
void USART1_Init(void)
{
    huart1.Instance = USART1;
    huart1.Init.BaudRate = 115200;
    huart1.Init.WordLength = UART_WORDLENGTH_8B;
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_NONE;
    huart1.Init.Mode = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&huart1);
		HAL_NVIC_SetPriority(USART1_IRQn,5,0);
		HAL_NVIC_EnableIRQ(USART1_IRQn );
		HAL_UART_Receive_IT(&huart1,&Rxbuff,1);
}

void HAL_UART_MspInit(UART_HandleTypeDef *huart)
{
	 if(huart->Instance==USART1)
	 {
			__HAL_RCC_USART1_CLK_ENABLE();
			__HAL_RCC_GPIOA_CLK_ENABLE();   /* USART1 在 GPIOA */

			GPIO_InitTypeDef gpio = {0};
			gpio.Pin = GPIO_PIN_9 | GPIO_PIN_10;
			gpio.Mode = GPIO_MODE_AF_PP;
			gpio.Pull = GPIO_PULLUP;
			gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
			gpio.Alternate = GPIO_AF7_USART1;
			HAL_GPIO_Init(GPIOA, &gpio);
	 }
	 
	 else if(huart->Instance==USART3)
	 {
			__HAL_RCC_USART3_CLK_ENABLE();
			__HAL_RCC_GPIOB_CLK_ENABLE();   /* USART1 在 GPIOA */

			GPIO_InitTypeDef gpio = {0};
			gpio.Pin = GPIO_PIN_10 | GPIO_PIN_11;
			gpio.Mode = GPIO_MODE_AF_PP;
			gpio.Pull = GPIO_PULLUP;
			gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
			gpio.Alternate = GPIO_AF7_USART3;
			HAL_GPIO_Init(GPIOB, &gpio);
	 }
		
}


void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if(huart->Instance == USART1)
    {
				BaseType_t prior = pdFALSE;
				xQueueSendFromISR(UsartQueue, &Rxbuff, &prior);
        HAL_UART_Receive_IT(&huart1, &Rxbuff, 1);
				portYIELD_FROM_ISR(prior);
    }
		else if(huart->Instance == USART3)
    {
				BaseType_t prior = pdFALSE;
				xQueueSendFromISR(EspQueue, &esp_buff, &prior);
        HAL_UART_Receive_IT(&huart3, &esp_buff, 1);
				portYIELD_FROM_ISR(prior);
    }
}



void USART3_Init(void)
{
    huart3.Instance = USART3;
    huart3.Init.BaudRate = 115200;
    huart3.Init.WordLength = UART_WORDLENGTH_8B;
    huart3.Init.StopBits = UART_STOPBITS_1;
    huart3.Init.Parity = UART_PARITY_NONE;
    huart3.Init.Mode = UART_MODE_TX_RX;
    huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart3.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&huart3);
		HAL_NVIC_SetPriority(USART3_IRQn,5,0);
		HAL_NVIC_EnableIRQ(USART3_IRQn );
		HAL_UART_Receive_IT(&huart3,&esp_buff,1);
}






void USART1_IRQHandler(void)
{
	HAL_UART_IRQHandler(&huart1);
}

void USART3_IRQHandler(void)
{
	HAL_UART_IRQHandler(&huart3);
}

int fputc(int ch, FILE *f)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, 1000);
    return ch;

}
