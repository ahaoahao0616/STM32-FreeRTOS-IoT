#include "stm32f4xx.h"                  // Device header
#ifndef __IIC_H
#define __IIC_H

#define  SCL_HIGH()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET)
#define  SCL_LOW()   HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_RESET)
#define  SDA_HIGH()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET)
#define  SDA_LOW()   HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET)
#define  SDA_READ()  HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_7)
void 	IIC_Init(void);
void IIC_Start(void);
void IIC_Stop(void);
void GetState(void);
void GetSensor(float *temp,float *humid);
#endif
