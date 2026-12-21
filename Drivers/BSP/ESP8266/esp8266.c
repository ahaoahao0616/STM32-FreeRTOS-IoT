#include "stm32f4xx.h"                  // Device header
#include "FreeRTOS.h"
#include "Usart.h"
#include "string.h"
#include "task.h"
#include "semphr.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "event_groups.h"
#include <stdio.h>
extern QueueHandle_t            EspQueue; 
extern UART_HandleTypeDef       huart3;
extern SemaphoreHandle_t xEspMutex;
extern EventGroupHandle_t xEventGroup; 
char buf[512];
extern uint16_t num;

uint8_t ESP8266_SendCmd(UART_HandleTypeDef *huart, char *cmd, char *ack,uint32_t ms)
{
		memset(buf, 0, sizeof(buf));num=0;
		HAL_UART_Transmit(huart, (uint8_t *)cmd, strlen(cmd), HAL_MAX_DELAY);
		vTaskDelay(pdMS_TO_TICKS(ms));
		buf[num]='\0';
		printf("receive:%s\r\n",buf);
		return (strstr(buf, ack) != NULL) ? 0 : 1;
}




void sendmessage(float temp,float humid)
{		
		  char data[128];
			sprintf(data,"AT+MQTTPUB=0,\"test/light\",\"{\\\"temperature\\\":%.1f\\,\\\"humid\\\":%.1f }\",0,0\r\n",temp,humid);
			if (ESP8266_SendCmd(&huart3, data, "OK", 3000) != 0)
				{
						xEventGroupClearBits(xEventGroup, 1);
						printf("MQTT publish failed\r\n");
					
				}
}

uint8_t ESP8266_MQTTCONNECT1(UART_HandleTypeDef *huart)
{
    
    char cmd[128];
		uint8_t flag=0;uint8_t try=0;
    sprintf(cmd, "AT+MQTTUSERCFG=0,1,\"esp8266_client_1\",\"\",\"\",0,0,\"\"\r\n");
    while(ESP8266_SendCmd(huart, cmd, "OK",8000)!=0&&try<3) {
				try++;
    }
		if(try>3)
		{
			flag=1;
		}
		 
    return flag;
}


uint8_t ESP8266_MQTTCONNECT2(UART_HandleTypeDef *huart)
{
    char cmd[128];
		uint8_t flag=0;uint8_t try=0;
		sprintf(cmd, "AT+MQTTCONN=0,\"broker.emqx.io\",1883,0\r\n");
    while(ESP8266_SendCmd(huart, cmd, "OK",15000) !=0&&try<3){try++;}
      if(try>=3)
			{
					flag=1;
			}
    return flag;
}


uint8_t Check_Connect()
{
		char *resp[]={"+MQTTCONN:0,6","+MQTTCONN:0,5","+MQTTCONN:0,4"};
		for(uint8_t i=0;i<3;i++)
		{
				if (ESP8266_SendCmd(&huart3, "AT+MQTTCONN?\r\n", resp[i], 2000) == 0) 
				{
					printf("MQTT 已连接\r\n");
					return 1;
				}
			else 
			 {
					printf("MQTT 未连接\r\n");
				 
				}	
		}
		
			 return 0;
}


void ESP8266_Init(UART_HandleTypeDef *huart)           //esp8266的初始换
{
  ESP8266_SendCmd(huart, "AT\r\n", "OK",1000);
	
	ESP8266_SendCmd(huart, "ATE1\r\n", "OK", 3000);
			
  ESP8266_SendCmd(huart, "AT+CWMODE=1\r\n", "OK", 3000);
			
	ESP8266_SendCmd(huart, "AT+RST\r\n", "ready", 5000);
	
}

uint8_t ESP8266_JoinAP(char *ssid, char *pwd)          //esp8266的wifi连接
{
    char cmd[64];
		uint8_t flag=0;
    sprintf(cmd, "AT+CWJAP=\"%s\",\"%s\"\r\n", ssid, pwd);
		uint8_t t=0;
     while(ESP8266_SendCmd(&huart3, cmd, "OK",15000)!=0&&t<3)
		 {
					t++;
					printf("join AP Failed\r\n");
		 }
		 if(t>3)
		 {flag=1;}
		 return flag;
}


void ESP8266_Connect()
{

		ESP8266_Init(&huart3);
		vTaskDelay(pdMS_TO_TICKS(2000));
     while (ESP8266_JoinAP("abc", "12345678") != 0) 
		{
			printf("Failed to join AP,END\r\n");
			return;
		}

		//MQTT客户端、参数配置
		while(ESP8266_MQTTCONNECT1(&huart3) != 0) 
			{
        printf("MQTT Config Failed!\r\n");
				return;
			} 
		
			//发起MQTT连接，连接上MQTT的服务器
		while(ESP8266_MQTTCONNECT2(&huart3) != 0) 
			{
        printf("MQTT Connect Failed!\n");
				return;
			} 
}
