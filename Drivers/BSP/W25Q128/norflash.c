#include "stm32f4xx.h"                  // Device header
#include "norflash.h"
#include "spi.h"
uint32_t count=0;
uint32_t addr_write=0x0;
uint32_t front=0;
uint32_t end=255;

void norflash_init(void)
{
		uint16_t id;
    __HAL_RCC_GPIOB_CLK_ENABLE();      /* NORFLASH CS脚 时钟使能 */
    GPIO_InitTypeDef gpio_init_struct;
    gpio_init_struct.Pin = GPIO_PIN_14;
    gpio_init_struct.Mode = GPIO_MODE_OUTPUT_PP;
    gpio_init_struct.Pull = GPIO_PULLUP;
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &gpio_init_struct); /* CS引脚模式设置(复用输出) */

    NORFLASH_CS(1);                         /* 取消片选 */

    spi1_init();                            /* 初始化SPI1 */
    
    id = norflash_read_id();   /* 读取FLASH ID. */

    //printf("ID:%x\r\n", g_norflash_type);
}

uint16_t norflash_read_id(void)
{
    uint16_t deviceid;

    NORFLASH_CS(0);
    spi1_read_write_byte(0x90);   									/* 发送读 ID 命令 */
    spi1_read_write_byte(0);                        /* 写入一个字节 */
    spi1_read_write_byte(0);
    spi1_read_write_byte(0);
    deviceid = spi1_read_write_byte(0xFF) << 8;     /* 读取高8位字节 */
    deviceid |= spi1_read_write_byte(0xFF);         /* 读取低8位字节 */
    NORFLASH_CS(1);

    return deviceid;
}


void wait_free()
{
		NORFLASH_CS(0);
    spi1_read_write_byte(0x05);      /* 发送读寄存器命令 */
    while((spi1_read_write_byte(0Xff)&0x01)==1);
    NORFLASH_CS(1);
}


void norflash_read(uint8_t *pbuf, uint32_t addr)
{
    uint16_t i;
    NORFLASH_CS(0);
    spi1_read_write_byte(0x03);       /* 发送读取命令 */             
    spi1_read_write_byte((uint8_t)((addr)>>16));     /* 发送 bit23 ~ bit16 地址 */
    spi1_read_write_byte((uint8_t)((addr)>>8));      /* 发送 bit15 ~ bit8  地址 */
    spi1_read_write_byte((uint8_t)addr); 
		
    for (i = 0; i <5; i++)
    {
        pbuf[i] = spi1_read_write_byte(0XFF);   /* 循环读取 */
    }
    
    NORFLASH_CS(1);
}


void norflash_write_page(uint8_t *pbuf)
{
    uint16_t i;
		
		if(end-addr_write<5)
		{
			addr_write+=1;
			end+=256;
		}
		
		
    NORFLASH_CS(0);
    spi1_read_write_byte(0x06);   /* 发送写使能 */
    NORFLASH_CS(1);
    NORFLASH_CS(0);
    spi1_read_write_byte(0x02);    /* 发送写页命令 */
    spi1_read_write_byte((uint8_t)((addr_write)>>16));     /* 发送 bit23 ~ bit16 地址 */
    spi1_read_write_byte((uint8_t)((addr_write)>>8));      /* 发送 bit15 ~ bit8  地址 */
    spi1_read_write_byte((uint8_t)addr_write); 
		
		 addr_write+=5;
	
		//存储进入里面的信息，包括时间(时，分，秒)，温度，湿度
	
    for (i = 0; i < 5; i++)
    {
        spi1_read_write_byte(pbuf[i]);          /* 循环读取 */
    }
    
    NORFLASH_CS(1);
		
    wait_free();
}



//擦除芯片
void norflash_erase_chip(void)
{
    NORFLASH_CS(0);
    spi1_read_write_byte(0x06);   /* 发送写使能 */
		NORFLASH_CS(1);
    
		wait_free();
	
    NORFLASH_CS(0);
    spi1_read_write_byte(0xC7);   
    NORFLASH_CS(1);
	
    wait_free();
}



//擦除指定的扇区
void norflash_erase_sector(uint32_t addr)
{
    //printf("fe:%x\r\n", saddr);   /* 监视falsh擦除情况,测试用 */
    addr *= 4096;
    NORFLASH_CS(0);
    spi1_read_write_byte(0x06);   /* 发送写使能 */
    NORFLASH_CS(1);

    NORFLASH_CS(0);
    spi1_read_write_byte(0x20);      //页擦除指令
    spi1_read_write_byte((uint8_t)((addr)>>16));     /* 发送 bit23 ~ bit16 地址 */
    spi1_read_write_byte((uint8_t)((addr)>>8));      /* 发送 bit15 ~ bit8  地址 */
    spi1_read_write_byte((uint8_t)addr); 
    NORFLASH_CS(1);
    
		wait_free();

}


