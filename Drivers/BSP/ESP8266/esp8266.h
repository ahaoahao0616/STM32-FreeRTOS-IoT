#ifndef _ESP8266_H
#define _ESP8266_H
#include "stm32f4xx.h"                  // Device header
void ESP8266_Connect(void);
void sendmessage(float temp,float humid);
uint8_t ESP8266_MQTTCONNECT(void);
uint8_t Check_Connect(void);
uint8_t ESP8266_SendCmd(UART_HandleTypeDef *huart, char *cmd, char *ack,uint32_t ms);
#endif
