#include "stm32f10x.h"
#include "main.h"

void System_Init() {
    RCC_Init();
}

void RCC_Init(void)
{
    // 复位 RCC 寄存器到默认状态
    RCC_DeInit();

    // 开启 HSE 外部高速晶振
    RCC_HSEConfig(RCC_HSE_ON);
    // 等待 HSE 稳定
    while (RCC_GetFlagStatus(RCC_FLAG_HSERDY) == RESET);

    // 配置 PLL
    // HSE 输入，倍频 9 倍
    // HSE = 8MHz → 8 * 9 = 72MHz
    RCC_PLLConfig(RCC_PLLSource_HSE_Div1, RCC_PLLMul_9);
    RCC_PLLCmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET);

    // AHB 预分频
    // 不分频，HCLK = SYSCLK = 72MHz
    RCC_HCLKConfig(RCC_SYSCLK_Div1);
    // APB1 预分频
    // 2 分频，PCLK1 = 36MHz
    RCC_PCLK1Config(RCC_HCLK_Div2);
    // APB2 预分频
    // 不分频，PCLK2 = 72MHz
    RCC_PCLK2Config(RCC_HCLK_Div1);

    // 选择 PLL 作为系统时钟源
    RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
    while (RCC_GetSYSCLKSource() != 0x08);
}



int main() {
    // 初始化RCC时钟
    RCC_Init();


    while (1) {

    }
}
