#include "stdlib.h"
#include "lcd.h"
#include "lcdfont.h"
#include "usart.h"
#include "lcd_ex.h"
#include "stdio.h"

SRAM_HandleTypeDef g_sram_handle;   /* SRAM句柄(用于控制LCD) */
extern unsigned char asc0_nums[][16];

/* LCD的画笔颜色和背景色 */
uint32_t g_point_color = 0xF800;    /* 画笔颜色 */
uint32_t g_back_color  = 0xFFFF;    /* 背景色 */

/* 管理LCD重要参数 */
_lcd_dev lcddev;


void lcd_wr_data(volatile uint16_t data)
{
    data = data;            /* 使用-O2优化的时候,必须插入的延时 */
    LCD->LCD_RAM = data;
}

/**
 * @brief       LCD写寄存器编号/地址函数
 * @param       regno: 寄存器编号/地址
 * @retval      无
 */
void lcd_wr_regno(volatile uint16_t regno)
{
    regno = regno;          /* 使用-O2优化的时候,必须插入的延时 */
    LCD->LCD_REG = regno;   /* 写入要写的寄存器序号 */
}

/**
 * @brief       LCD写寄存器
 * @param       regno:寄存器编号/地址
 * @param       data:要写入的数据
 * @retval      无
 */
void lcd_write_reg(uint16_t regno, uint16_t data)
{
    LCD->LCD_REG = regno;   /* 写入要写的寄存器序号 */
    LCD->LCD_RAM = data;    /* 写入数据 */
}

/**
 * @brief       LCD延时函数,仅用于部分在mdk -O1时间优化时需要设置的地方
 * @param       t:延时的数值
 * @retval      无
 */
static void lcd_opt_delay(uint32_t i)
{
    while (i--); /* 使用AC6时空循环可能被优化,可使用while(1) __asm volatile(""); */
}

/**
 * @brief       LCD读数据
 * @param       无
 * @retval      读取到的数据
 */
static uint16_t lcd_rd_data(void)
{
    volatile uint16_t ram;  /* 防止被优化 */
    lcd_opt_delay(2);
    ram = LCD->LCD_RAM;
    return ram;
}

/**
 * @brief       准备写GRAM
 * @param       无
 * @retval      无
 */
void lcd_write_ram_prepare(void)
{
    LCD->LCD_REG = lcddev.wramcmd;
}

//读取点的颜色
uint32_t lcd_read_point(uint16_t x, uint16_t y)
{
    uint16_t r = 0;

    if (x >= lcddev.width || y >= lcddev.height)
    {
        return 0;   /* 超过了范围,直接返回 */
    }

    lcd_set_cursor(x, y);       /* 设置坐标 */
    lcd_wr_regno(0x2E);     
    r = lcd_rd_data();          /* 假读(dummy read) */
    r = lcd_rd_data();          /* 实际坐标颜色 */   
    return r;
    
}

/* 开启显示 */
void lcd_display_on(void)
{
    lcd_wr_regno(0x29);     
}


/* 关闭显示 */
void lcd_display_off(void)
{
   lcd_wr_regno(0x28);     
}


//用于设置光标的位置
void lcd_set_cursor(uint16_t x, uint16_t y)
{
   
   lcd_wr_regno(lcddev.setxcmd);
   lcd_wr_data(x >> 8);
   lcd_wr_data(x & 0xFF);
   lcd_wr_regno(lcddev.setycmd);
   lcd_wr_data(y >> 8);
   lcd_wr_data(y & 0xFF);
    
}



//用于一个字的显示
void show_num(uint16_t x,uint16_t y,uint8_t num)
{
	for(uint8_t i=0;i<16;i++)
	{
		lcd_set_cursor(x,y+i);
		lcd_wr_regno(0x2C);
		for(uint8_t j=0;j<8;j++)
		{
			
				if(((asc0_nums[num][i]>>(7-j))&(0x01))==1)
				{
					lcd_wr_data(0xF800);
				}
				else
				{
					lcd_wr_data(0xFFFF);
				}
		}
	}
}

void show_int(uint16_t x,uint16_t y,uint8_t num)
{
		show_num(x,y,num/10);
		show_num(x+8,y,num%10);
}


//显示5个数据就可以了，中间的一位是小数点
void show_float(uint16_t x,uint16_t y,float nums)
{
		uint16_t tp=nums*100;
		show_num(x,y,tp/1000);
		show_num(x+8,y,tp%1000/100);
		show_num(x+16,y,10);
		show_num(x+24,y,tp%100/10);
		show_num(x+32,y,tp%10);
}



//显示一个中文汉字
void show_chinese(uint16_t x,uint16_t y,unsigned char data[])
{
	uint8_t ver=0;
		for(uint8_t i=0;i<16;i++)
			{
					lcd_set_cursor(x,y+i);
					lcd_wr_regno(0x2C);
				for(uint8_t j=0;j<2;j++)
				{
							for(uint8_t k=0;k<8;k++)
							{
								if(((data[ver]>>(7-k))&(0x01))==1)
								{
									lcd_wr_data(0xF800); 
								}
								else
								{
									lcd_wr_data(0xFFFF);
								}
							}
							ver++;
				}		
			}
}


void show_sentence(uint16_t x,uint16_t y ,uint16_t num,unsigned char data[][32])
{
		for(uint8_t i=0;i<num;i++)
		{
				show_chinese(x+i*16,y,data[i]);
		}
}



/**
 * @brief       设置LCD显示方向
 * @param       dir:0,竖屏; 1,横屏
 * @retval      无
 */
void lcd_display_dir()
{   
    lcddev.wramcmd = 0x2C;           //表示开始写显存指令，把接口数据当作像素颜色
    lcddev.setxcmd = 0x2A;           //表示设置x轴的指令
    lcddev.setycmd = 0x2B;    			 //表示设置x轴的指令
    lcddev.width = 320;
    lcddev.height = 480;
		    
		lcd_write_reg(0x36, 0x08);      /* 默认扫描方向 */
    lcd_wr_regno(lcddev.setxcmd);
    lcd_wr_data(0);
    lcd_wr_data(0);
    lcd_wr_data((lcddev.width - 1) >> 8);
    lcd_wr_data((lcddev.width - 1) & 0xFF);
    lcd_wr_regno(lcddev.setycmd);
    lcd_wr_data(0);
    lcd_wr_data(0);
    lcd_wr_data((lcddev.height - 1) >> 8);
    lcd_wr_data((lcddev.height - 1) & 0xFF);
}



void HAL_SRAM_MspInit(SRAM_HandleTypeDef *hsram)
{
    GPIO_InitTypeDef gpio_init_struct;

    __HAL_RCC_FSMC_CLK_ENABLE();            /* 使能FSMC时钟 */
    __HAL_RCC_GPIOD_CLK_ENABLE();           /* 使能GPIOD时钟 */
    __HAL_RCC_GPIOE_CLK_ENABLE();           /* 使能GPIOE时钟 */

    /* 初始化PD0,1, 8,9,10,14,15 */
    gpio_init_struct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_8 \
                           | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_14 | GPIO_PIN_15;
    gpio_init_struct.Mode = GPIO_MODE_AF_PP;            /* 推挽复用 */
    gpio_init_struct.Pull = GPIO_PULLUP;                /* 上拉 */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH;      /* 高速 */
    gpio_init_struct.Alternate = GPIO_AF12_FSMC;        /* 复用为FSMC */

    HAL_GPIO_Init(GPIOD, &gpio_init_struct);            /* 初始化 */

    /* 初始化PE7,8,9,10,11,12,13,14,15 */
    gpio_init_struct.Pin = GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 \
                           | GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
    HAL_GPIO_Init(GPIOE, &gpio_init_struct);
}


void lcd_init(void)
{
    GPIO_InitTypeDef gpio_init_struct;
    FSMC_NORSRAM_TimingTypeDef fsmc_read_handle;
    FSMC_NORSRAM_TimingTypeDef fsmc_write_handle;

    __HAL_RCC_GPIOD_CLK_ENABLE();   /* LCD_CS脚时钟使能 */
    __HAL_RCC_GPIOD_CLK_ENABLE();   /* LCD_WR脚时钟使能 */
    __HAL_RCC_GPIOB_CLK_ENABLE();   /* LCD_RD脚时钟使能 */
    __HAL_RCC_GPIOG_CLK_ENABLE();   /* LCD_RS脚时钟使能 */
    __HAL_RCC_GPIOF_CLK_ENABLE();   /* LCD_BL脚时钟使能 */
    
    gpio_init_struct.Pin = GPIO_PIN_12;
    gpio_init_struct.Mode = GPIO_MODE_AF_PP;                /* 推挽复用 */
    gpio_init_struct.Pull = GPIO_PULLUP;                    /* 上拉 */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH;          /* 高速 */
    gpio_init_struct.Alternate = GPIO_AF12_FSMC;            /* 复用为FSMC */
    HAL_GPIO_Init(GPIOG, &gpio_init_struct);     /* 初始化LCD_CS引脚 */

    gpio_init_struct.Pin = GPIO_PIN_5;
    HAL_GPIO_Init(GPIOD, &gpio_init_struct);     /* 初始化LCD_WR引脚 */

    gpio_init_struct.Pin = GPIO_PIN_4;
    HAL_GPIO_Init(GPIOD, &gpio_init_struct);     /* 初始化LCD_RD引脚 */

    gpio_init_struct.Pin = GPIO_PIN_12;
    HAL_GPIO_Init(GPIOF, &gpio_init_struct);     /* 初始化LCD_RS引脚 */

    gpio_init_struct.Pin = GPIO_PIN_15;
    gpio_init_struct.Mode = GPIO_MODE_OUTPUT_PP;            /* 推挽输出 */
    HAL_GPIO_Init(GPIOB, &gpio_init_struct);     /* LCD_BL引脚模式设置(推挽输出) */

    g_sram_handle.Instance = FSMC_NORSRAM_DEVICE;
    g_sram_handle.Extended = FSMC_NORSRAM_EXTENDED_DEVICE;
    
    g_sram_handle.Init.NSBank = FSMC_NORSRAM_BANK4;                        /* 使用NE4 */
    g_sram_handle.Init.DataAddressMux = FSMC_DATA_ADDRESS_MUX_DISABLE;     /* 地址/数据线不复用 */
    g_sram_handle.Init.MemoryDataWidth = FSMC_NORSRAM_MEM_BUS_WIDTH_16;    /* 16位数据宽度 */
    g_sram_handle.Init.BurstAccessMode = FSMC_BURST_ACCESS_MODE_DISABLE;   /* 是否使能突发访问,仅对同步突发存储器有效,此处未用到 */
    g_sram_handle.Init.WaitSignalPolarity = FSMC_WAIT_SIGNAL_POLARITY_LOW; /* 等待信号的极性,仅在突发模式访问下有用 */
    g_sram_handle.Init.WaitSignalActive = FSMC_WAIT_TIMING_BEFORE_WS;      /* 存储器是在等待周期之前的一个时钟周期还是等待周期期间使能NWAIT */
    g_sram_handle.Init.WriteOperation = FSMC_WRITE_OPERATION_ENABLE;       /* 存储器写使能 */
    g_sram_handle.Init.WaitSignal = FSMC_WAIT_SIGNAL_DISABLE;              /* 等待使能位,此处未用到 */
    g_sram_handle.Init.ExtendedMode = FSMC_EXTENDED_MODE_ENABLE;           /* 读写使用不同的时序 */
    g_sram_handle.Init.AsynchronousWait = FSMC_ASYNCHRONOUS_WAIT_DISABLE;  /* 是否使能同步传输模式下的等待信号,此处未用到 */
    g_sram_handle.Init.WriteBurst = FSMC_WRITE_BURST_DISABLE;              /* 禁止突发写 */
    
    /* FSMC读时序控制寄存器 */
    fsmc_read_handle.AddressSetupTime = 0x0F;           /* 地址建立时间(ADDSET)为15个fsmc_ker_ck(1/168=6)即6*15=90ns */
    fsmc_read_handle.AddressHoldTime = 0x00;            /* 地址保持时间(ADDHLD) 模式A是没有用到 */
    fsmc_read_handle.DataSetupTime = 60;                /* 数据保存时间(DATAST)为60个fsmc_ker_ck=6*60=360ns */
                                                        /* 因为液晶驱动IC的读数据的时候,速度不能太快,尤其是个别奇葩芯片 */
    fsmc_read_handle.AccessMode = FSMC_ACCESS_MODE_A;   /* 模式A */
    
    /* FSMC写时序控制寄存器 */
    fsmc_write_handle.AddressSetupTime = 9;             /* 地址建立时间(ADDSET)为9个fsmc_ker_ck=6*9=54ns */
    fsmc_write_handle.AddressHoldTime = 0x00;           /* 地址保持时间(ADDHLD) 模式A是没有用到 */
    fsmc_write_handle.DataSetupTime = 9;                /* 数据保存时间(DATAST)为9个fsmc_ker_ck=6*9=54ns */
                                                        /* 注意：某些液晶驱动IC的写信号脉宽，最少也得50ns */
    fsmc_write_handle.AccessMode = FSMC_ACCESS_MODE_A;  /* 模式A */
    
    HAL_SRAM_Init(&g_sram_handle, &fsmc_read_handle, &fsmc_write_handle);
    delay_ms(50);        
        
		lcddev.id=7796;
    
		printf("LCD ID:%x\r\n", lcddev.id); /* 打印LCD ID */
		
		 lcd_ex_st7796_reginit();
     fsmc_write_handle.AddressSetupTime = 1; /* 地址建立时间(ADDSET)为1个fsmc_ker_ck=6*1=6ns */
     fsmc_write_handle.DataSetupTime = 1;    /* 数据保持时间(DATAST)为1个fsmc_ker_ck=6*1=6ns */
     FSMC_NORSRAM_Extended_Timing_Init(g_sram_handle.Extended, &fsmc_write_handle, g_sram_handle.Init.NSBank, g_sram_handle.Init.ExtendedMode);


    lcd_display_dir(); /* 默认为竖屏 */
    LCD_BL(1);          /* 点亮背光 */
    lcd_clear(0xFFFF);
}


void lcd_clear(uint16_t color)
{
    uint32_t index = 0;
    uint32_t totalpoint = lcddev.width;

    totalpoint *= lcddev.height;    /* 得到总点数 */
    lcd_set_cursor(0x00, 0x0000);   /* 设置光标位置 */
    lcd_write_ram_prepare();        /* 开始写入GRAM */

    for (index = 0; index < totalpoint; index++)
    {
        LCD->LCD_RAM = color;
    }
}
