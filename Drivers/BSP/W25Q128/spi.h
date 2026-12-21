#ifndef __SPI_H_
#define __SPI_H_
#include "stm32f4xx.h"                  // Device header
void spi1_init(void);
uint8_t spi1_read_write_byte(uint8_t txdata);
#endif
