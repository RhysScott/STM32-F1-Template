#ifndef __USART_H
#define __USART_H

#include "stm32f10x.h"
#include <stdio.h>

#define BSP_UART_SELECT_NUM     1

#if (BSP_UART_SELECT_NUM == 1)
#define BSP_UART_SEL            USART1
#define BSP_UART_RCC_GPIO       RCC_APB2Periph_GPIOA
#define BSP_UART_RCC_PERIPH     RCC_APB2Periph_USART1
#define BSP_UART_TX_PORT        GPIOA
#define BSP_UART_TX_PIN         GPIO_Pin_9
#define BSP_UART_RX_PORT        GPIOA
#define BSP_UART_RX_PIN         GPIO_Pin_10
#define BSP_UART_BAUDRATE       115200
#define BSP_UART_NVIC_IRQ       USART1_IRQn
#elif (BSP_UART_SELECT_NUM == 2)
#define BSP_UART_SEL            USART2
#define BSP_UART_RCC_GPIO       RCC_APB2Periph_GPIOA
#define BSP_UART_RCC_PERIPH     RCC_APB1Periph_USART2
#define BSP_UART_TX_PORT        GPIOA
#define BSP_UART_TX_PIN         GPIO_Pin_2
#define BSP_UART_RX_PORT        GPIOA
#define BSP_UART_RX_PIN         GPIO_Pin_3
#define BSP_UART_BAUDRATE       115200
#define BSP_UART_NVIC_IRQ       USART2_IRQn
#elif (BSP_UART_SELECT_NUM == 3)
#define BSP_UART_SEL            USART3
#define BSP_UART_RCC_GPIO       RCC_APB2Periph_GPIOB
#define BSP_UART_RCC_PERIPH     RCC_APB1Periph_USART3
#define BSP_UART_TX_PORT        GPIOB
#define BSP_UART_TX_PIN         GPIO_Pin_10
#define BSP_UART_RX_PORT        GPIOB
#define BSP_UART_RX_PIN         GPIO_Pin_11
#define BSP_UART_BAUDRATE       115200
#define BSP_UART_NVIC_IRQ       USART3_IRQn
#endif

#define BSP_UART_RX_BUF_SIZE     128

void BSP_UART_Init(void);
void BSP_UART_SendByte(uint8_t dat);
void BSP_UART_SendString(char *str);
void BSP_UART_Printf(char *fmt, ...);

uint8_t BSP_UART_GetRxData(void);
uint8_t BSP_UART_IsRxReady(void);

#endif
