#include "delay.h"

#define DWT_CR        (*(volatile uint32_t *)0xE0001000)
#define DWT_CYCCNT    (*(volatile uint32_t *)0xE0001004)
#define DEMCR         (*(volatile uint32_t *)0xE000EDFC)

#define DEMCR_TRCENA       (1UL << 24)
#define DWT_CYCCNTENA      (1UL << 0)

extern uint32_t SystemCoreClock;

void Delay_Init(void)
{
    DEMCR |= DEMCR_TRCENA;
    DWT_CYCCNT = 0;
    DWT_CR |= DWT_CYCCNTENA;
}

void Delay_us(uint32_t us)
{
    volatile uint32_t i;
    while(us--)
        for(i = 0; i < 12; i++);
}

void Delay_ms(uint32_t ms)
{
    while (ms--)
    {
        Delay_us(1000);
    }
}
