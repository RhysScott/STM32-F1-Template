#include "usart.h"
#include <stdarg.h>

static uint8_t bsp_uart_rx_buf;
static uint8_t bsp_uart_rx_flag = 0;

void BSP_UART_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    USART_InitTypeDef USART_InitStruct;
    NVIC_InitTypeDef NVIC_InitStruct;

    RCC_APB2PeriphClockCmd(BSP_UART_RCC_GPIO, ENABLE);
#if (BSP_UART_SELECT_NUM == 1)
    RCC_APB2PeriphClockCmd(BSP_UART_RCC_PERIPH, ENABLE);
#else
    RCC_APB1PeriphClockCmd(BSP_UART_RCC_PERIPH, ENABLE);
#endif

    GPIO_InitStruct.GPIO_Pin   = BSP_UART_TX_PIN;
    GPIO_InitStruct.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BSP_UART_TX_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin  = BSP_UART_RX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(BSP_UART_RX_PORT, &GPIO_InitStruct);

    USART_InitStruct.USART_BaudRate            = BSP_UART_BAUDRATE;
    USART_InitStruct.USART_WordLength          = USART_WordLength_8b;
    USART_InitStruct.USART_StopBits            = USART_StopBits_1;
    USART_InitStruct.USART_Parity              = USART_Parity_No;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStruct.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(BSP_UART_SEL, &USART_InitStruct);

    USART_ITConfig(BSP_UART_SEL, USART_IT_RXNE, ENABLE);

    NVIC_InitStruct.NVIC_IRQChannel                   = BSP_UART_NVIC_IRQ;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStruct.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStruct);

    USART_Cmd(BSP_UART_SEL, ENABLE);
}

void BSP_UART_SendByte(uint8_t dat)
{
    USART_SendData(BSP_UART_SEL, dat);
    while (USART_GetFlagStatus(BSP_UART_SEL, USART_FLAG_TXE) == RESET);
}

void BSP_UART_SendString(char *str)
{
    while (*str != '\0')
    {
        BSP_UART_SendByte(*str++);
    }
}

void BSP_UART_Printf(char *fmt, ...)
{
    va_list ap;
    char buf[128];
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    BSP_UART_SendString(buf);
}

uint8_t BSP_UART_GetRxData(void)
{
    bsp_uart_rx_flag = 0;
    return bsp_uart_rx_buf;
}

uint8_t BSP_UART_IsRxReady(void)
{
    return bsp_uart_rx_flag;
}

#if (BSP_UART_SELECT_NUM == 1)
void USART1_IRQHandler(void)
{
    if(USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
    {
        USART_ClearITPendingBit(USART1, USART_IT_RXNE);
        bsp_uart_rx_buf = USART_ReceiveData(USART1);
        bsp_uart_rx_flag = 1;
    }
}
#elif (BSP_UART_SELECT_NUM == 2)
void USART2_IRQHandler(void)
{
    if(USART_GetITStatus(USART2, USART_IT_RXNE) != RESET)
    {
        USART_ClearITPendingBit(USART2, USART_IT_RXNE);
        bsp_uart_rx_buf = USART_ReceiveData(USART2);
        bsp_uart_rx_flag = 1;
    }
}
#elif (BSP_UART_SELECT_NUM == 3)
void USART3_IRQHandler(void)
{
    if(USART_GetITStatus(USART3, USART_IT_RXNE) != RESET)
    {
        USART_ClearITPendingBit(USART3, USART_IT_RXNE);
        bsp_uart_rx_buf = USART_ReceiveData(USART3);
        bsp_uart_rx_flag = 1;
    }
}
#endif
