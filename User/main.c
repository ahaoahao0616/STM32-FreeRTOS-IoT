#include "stm32f4xx_hal.h"
#include <stdio.h>
#include "ClockTree.h"
#include "Usart.h"
#include "key.h"
#include "delay.h"
#include "tim.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "FreeRTOS_demo.h"
#include "lcd.h"
#include "iic.h"
#include "led.h"
#include "norflash.h"


int main(void)
{
    HAL_Init();
    SystemClock_Config();		
		delay_init();
		key_init();
		USART1_Init();
		USART3_Init();
		IIC_Init();
		lcd_init();
		LED_Init();
		norflash_init();
		printf("开始刷新......\r\n");
		norflash_erase_chip();
		printf("刷新完成\r\n");
		//用按键设置初始的时间
		//按键设置好时钟后，这个再开启任务的创建
	
		freertos_demo();
		
	
    while (1)
    {
        
    }
		
}



