#include "stm32f4xx.h" // Device header
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "stdio.h"
#include "string.h"
#include "led.h"
#include "esp8266.h"
#include "event_groups.h"
#include "lcd.h"
#include "iic.h"
#include "tim.h"
#include "norflash.h"

TaskHandle_t            Time_Handler;
TaskHandle_t            StartTask_Handler; 
TaskHandle_t            Task1_Handler; 
TaskHandle_t            Task2_Handler; 
TaskHandle_t            Task3_Handler; 
TaskHandle_t            Task4_Handler;
TaskHandle_t            Task5_Handler;
TaskHandle_t            Task6_Handler;
TaskHandle_t            Task7_Handler;
SemaphoreHandle_t  keySem;
SemaphoreHandle_t  HistorySem;    //用来开启和进行历史信息显示的按钮
SemaphoreHandle_t  xEspMutex;
EventGroupHandle_t xEventGroup;        //事件标志组
//事件标志组：第一位用于标志mqtt连接成功，可以往服务器里面发送信息
//事件标志组：第二位用于表示获取传感器数据成功，lcd可以显示数据
//事件标志组：第三位用于表示获取传感器数据成功，Esp可以发送数据

SemaphoreHandle_t xTimerSem;               //定时器的二值信号量
uint8_t flag_mqtt=0;
extern uint8_t hour;
extern uint8_t minute;
extern uint8_t second;
extern QueueHandle_t            UsartQueue;       //串口接收队列
extern QueueHandle_t            EspQueue;
extern char buf[512];
extern unsigned char asc_1206[8][32];
extern unsigned char asc0_1206[11][32];
extern unsigned char ase_temp[][32];
extern unsigned char ase_humid[][32];
extern unsigned char ase_clock[][32];
extern unsigned char ase_hour[][32];
extern unsigned char ase_minute[][32];
extern unsigned char ase_second[][32];
extern unsigned char ase_history[][32];

uint8_t start_all=0;
float temp;
float humid;
extern UART_HandleTypeDef       huart3;
void time_task(void *pvParameters);
void start_task(void *pvParameters); 
void vLcdTask(void *pvParameters);
void task2(void *p);
void vUsartTask(void *p);
void vESP8266Task_Receive(void *p);
void vESP8266Task_Send(void *p);
void Solve_Uartcmd(const char *cmd);
uint8_t Solve_Espcmd(const char *cmd);
void vGetSensor(void *p);
void vHistoryTask(void *pvParameters);
void freertos_demo()
{
	printf("hello,start");
	UsartQueue = xQueueCreate(20, sizeof(uint8_t)); 
	EspQueue = xQueueCreate(512, sizeof(uint8_t)); 
	keySem = xSemaphoreCreateBinary();
	HistorySem = xSemaphoreCreateBinary();	
	xTimerSem = xSemaphoreCreateBinary();
	xEventGroup = xEventGroupCreate();
	xEspMutex   = xSemaphoreCreateMutex();     
	xTaskCreate(time_task,"time_task",128,NULL,2,&Time_Handler);
	vTaskStartScheduler();   //开启任务调度
}


void time_task(void *pvParameters)
{
			hour=0;
			minute=0;
			second=0;
		
		printf("time-set\r\n");
		
		lcd_clear(0xFFFF);
		show_sentence(30,50,7,ase_clock);
		show_sentence(30,100,3,ase_hour);
		show_sentence(30,150,3,ase_minute);
		show_sentence(30,200,3,ase_second);
	while(1)
	{
			show_int(75,100,hour);
			show_int(75,150,minute);
			show_int(75,200,second);
	
		if(xSemaphoreTake(HistorySem, 0))
		{
				printf("create task\r\n");
				lcd_clear(0xFFFF);
				show_int(30,30,hour);
				show_chinese(46,30,ase_humid[2]);
				show_int(64,30,minute);
				show_chinese(80,30,ase_humid[2]);
				show_int(96,30,second);
				show_sentence(30,80,8,asc_1206);
				show_sentence(30,130,11,asc0_1206);
				show_sentence(30,180,3,ase_temp);
				show_sentence(30,230,3,ase_humid);
				taskENTER_CRITICAL();
				xTaskCreate(start_task,"start_task",128,NULL,1,&StartTask_Handler);
				vTaskDelete(Time_Handler);
				taskEXIT_CRITICAL();          
		}
	}
		
			
		
}

void start_task(void *pvParameters)
{
		taskENTER_CRITICAL();
		xTaskCreate(vLcdTask,"task1",128,NULL,2,&Task1_Handler);        						//lcd显示任务
		xTaskCreate(task2,"task2",1024,NULL,6, &Task2_Handler);          						//按键触发中断任务
		xTaskCreate(vUsartTask,"task3",128,NULL,3,&Task3_Handler); 	   						  //出口接收到信息后的任务
		xTaskCreate(vESP8266Task_Receive,"task4",1024,NULL,4,&Task4_Handler);				//esp接收信息
		xTaskCreate(vESP8266Task_Send,"task5",1024,NULL,5, &Task5_Handler);					//esp发送信息
		xTaskCreate(vGetSensor,"task6",128,NULL,3,&Task6_Handler);										//获取环境的温度湿度和气压值
		xTaskCreate(vHistoryTask,"vHistoryTask",512,NULL,6,&Task7_Handler);					
	  vTaskDelete(StartTask_Handler); 
    taskEXIT_CRITICAL();          
}


uint8_t sensor_buf[5];

void vLcdTask(void *pvParameters)
{
		tim_init();
		while(1)
		{
					show_int(30,30,hour);
					show_chinese(46,30,ase_humid[2]);
					show_int(64,30,minute);
					show_chinese(80,30,ase_humid[2]);
					show_int(96,30,second);
					show_float(85,180,temp);
					show_float(85,230,humid);
			  vTaskDelay(pdMS_TO_TICKS(1000));
		}
		
}

void vHistoryTask(void *pvParameters)
{
	uint8_t pbuf[8];
	uint32_t addr=0;
		while(1)
		{
				xSemaphoreTake(HistorySem, portMAX_DELAY);
				printf("read history\r\n");
				norflash_read(pbuf, addr);
				for(uint8_t j=0;j<5;j++)
				{
					printf("data:%d\r\n",pbuf[j]);
				}
				show_sentence(30,280,7,ase_history);
				
				show_int(30,330,pbuf[0]);
				show_chinese(46,330,ase_humid[2]);
				show_int(62,330,pbuf[1]);
				show_chinese(78,330,ase_humid[2]);
				show_int(94,330,pbuf[2]);
				
				show_sentence(30,380,3,ase_temp);
				show_sentence(30,430,3,ase_humid);
				show_int(78,380,pbuf[3]);
				show_int(78,430,pbuf[4]);
				
				
				
				addr+=5;		
		}
}


void task2(void *pvParameters)
{
		while(1)
		{
			xSemaphoreTake(keySem, portMAX_DELAY);    //这个用来进行esp8266的重新连接，用按钮进行这个控制
			printf("work,hard\r\n");
			ESP8266_Connect();
			flag_mqtt=0;
			xEventGroupSetBits(xEventGroup, 1);
		}
}

void vUsartTask(void *pvParameters)
{
	
		uint8_t  byte;
    char     cmd[64];       
    uint16_t idx  = 0;

    while(1)
    {
        if (xQueueReceive(UsartQueue, &byte, portMAX_DELAY) == pdTRUE)
        {
            if (byte == '\n' || byte == '\r')       
            {
                if (idx > 0)                        
                {
                    cmd[idx] = '\0';                
                    Solve_Uartcmd(cmd);					//进行接收到的信息的处理				
                    idx = 0;                         
                }
            }
            else if (idx < sizeof(cmd) - 1)         
            {
                cmd[idx++] = byte;
            }
            else                                 
            {
                idx = 0;
            }
        }
    }
}

uint16_t num=0;
void vESP8266Task_Receive(void * pv)
{
		uint8_t number;
		uint8_t data;
		char *p;
		char     cmd[256];
		while(1)
		{
				 if (xQueueReceive(EspQueue, &data, portMAX_DELAY) == pdTRUE)
        {		
            
						 if (num < sizeof(buf) - 1)        
							{
                buf[num++] = data;
								buf[num] = '\0';
								if(strstr(buf, "+MQTTSUBRECV:") !=NULL)
								{
										if(buf[num-1]=='\r')
										{
											buf[num-1] = '\0';
											printf("%s\r\n",buf);
											p=strstr(buf,"\"command\"");
											 p = strchr(p, ':');          /* 找到 "command" 后面的冒号 */
											if (p != NULL)
											{
													number = atoi(p + 1);   /* atoi 会自动跳过空格，读出 1 */
													printf("command = %d\r\n", number);
											}
											if(number==1)
											{
												
											}
											memset(buf, 0, sizeof(buf));
										}
								}
								else 
								{
									buf[num]=0;
								}
							}
				}
			
		}
}
		



void vESP8266Task_Send(void *p)
{
	uint8_t response=0;
	
		while(1)
		{
			if(flag_mqtt==0)
			{
				flag_mqtt=Check_Connect();
				printf("connect mqtt severver\r\n");
				
				if(flag_mqtt==1)
				{
					xEventGroupSetBits(xEventGroup, 1);
					if (ESP8266_SendCmd(&huart3, "AT+MQTTSUB=0,\"test/hello\",0\r\n", "OK", 3000) == 0)
					{
							printf("订阅成功！\r\n");
					}
				}
			}
				
						
				xEventGroupWaitBits(xEventGroup,
										0x1, 																			// 关注第0位
                    pdFALSE,                                 	// 读完清零
                    pdTRUE,                                   // pdTRUE=必须两位都为1；pdFALSE=任一为1即可
                    portMAX_DELAY);
			xEventGroupWaitBits(xEventGroup,
										0x4, 																			// 关注第0位
                    pdTRUE,                                 	// 读完清零
                    pdTRUE,                                   // pdTRUE=必须两位都为1；pdFALSE=任一为1即可
                    portMAX_DELAY);
				sendmessage(temp,humid);
		}
}


void vGetSensor(void *p)
{
	while(1)
	{
			if(xSemaphoreTake(xTimerSem, portMAX_DELAY) == pdTRUE)
				{
						GetSensor(&temp,&humid);//获取传感器数据
						
						xEventGroupSetBits(xEventGroup, 4);
						if((xEventGroupGetBits(xEventGroup)&1)==0)         //这个表示mqtt连接没有成功，这个需要将数据存储到本地
						{
							sensor_buf[0]=hour;
							sensor_buf[1]=minute;
							sensor_buf[2]=second;
							sensor_buf[3]=temp;
							sensor_buf[4]=humid;
							norflash_write_page(sensor_buf);
							printf("save data successfully\r\n");
						}
				}
	}
}




void Solve_Uartcmd(const char *cmd)
{
    if      (strcmp(cmd, "LED_ON")  == 0)  LED0_ON;
    else if (strcmp(cmd, "LED_OFF") == 0)  LED0_OFF;
    else
    {
			printf("ERROR:%s\r\n",cmd);
    }
}







	

