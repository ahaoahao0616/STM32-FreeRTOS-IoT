#include "stm32f4xx.h"                  // Device header
SPI_HandleTypeDef g_spi1_handler;
void spi1_init()
{
	__HAL_RCC_SPI1_CLK_ENABLE();
	g_spi1_handler.Instance=SPI1;
	g_spi1_handler.Init.Mode=SPI_MODE_MASTER;
	g_spi1_handler.Init.CLKPhase=SPI_PHASE_2EDGE;
	g_spi1_handler.Init.CLKPolarity=SPI_POLARITY_HIGH;
	g_spi1_handler.Init.CRCCalculation=SPI_CRCCALCULATION_DISABLE;
	g_spi1_handler.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_4;
	g_spi1_handler.Init.DataSize= SPI_DATASIZE_8BIT;
	g_spi1_handler.Init.Direction=SPI_DIRECTION_2LINES;
	g_spi1_handler.Init.FirstBit=SPI_FIRSTBIT_MSB;
	g_spi1_handler.Init.NSS=SPI_NSS_SOFT;
	g_spi1_handler.Init.TIMode=SPI_TIMODE_DISABLE;
	HAL_SPI_Init(&g_spi1_handler);
	__HAL_SPI_ENABLE(&g_spi1_handler);
}


void HAL_SPI_MspInit(SPI_HandleTypeDef *spi)
{
    GPIO_InitTypeDef gpio_init_struct;
    if (spi->Instance == SPI1)
    {
        __HAL_RCC_GPIOB_CLK_ENABLE();

        /* SCK引脚模式设置(复用输出) */
        gpio_init_struct.Pin = GPIO_PIN_3;
        gpio_init_struct.Mode = GPIO_MODE_AF_PP;
        gpio_init_struct.Pull = GPIO_PULLUP;
        gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH;
        gpio_init_struct.Alternate = GPIO_AF5_SPI1;
        HAL_GPIO_Init(GPIOB, &gpio_init_struct);

        /* MISO引脚模式设置(复用输出) */
        gpio_init_struct.Pin = GPIO_PIN_4;
        HAL_GPIO_Init(GPIOB, &gpio_init_struct);

        /* MOSI引脚模式设置(复用输出) */
        gpio_init_struct.Pin = GPIO_PIN_5;
        HAL_GPIO_Init(GPIOB, &gpio_init_struct);
    }
}

uint8_t spi1_read_write_byte(uint8_t txdata)
{
    uint8_t rxdata;
    HAL_SPI_TransmitReceive(&g_spi1_handler, &txdata, &rxdata, 1, 1000);
    return rxdata; /* 返回收到的数据 */
}
