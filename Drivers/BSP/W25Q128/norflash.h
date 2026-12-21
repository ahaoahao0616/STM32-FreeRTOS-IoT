#ifndef __NORFLASH_H
#define __NORFLASH_H
#include "stm32f4xx.h"     
#define NORFLASH_CS(x)      do{ x ? \
                                  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_SET) : \
                                  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_RESET); \
                            }while(0)

uint16_t norflash_read_id(void);
void norflash_init(void);
void norflash_write_page(uint8_t *pbuf);
void norflash_erase_chip(void);
void norflash_read(uint8_t *pbuf, uint32_t addr);														
#endif




														