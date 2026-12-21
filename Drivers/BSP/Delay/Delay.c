#include "stm32f4xx.h"  
void delay_init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;  // 使能DWT
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;             // 开始计数
}

void delay_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = us * (SystemCoreClock / 1000000);  // 168MHz→每μs 168个周期
    while ((DWT->CYCCNT - start) < ticks);
}

void delay_ms(uint32_t ms)
{
	delay_us(ms*1000);
}
