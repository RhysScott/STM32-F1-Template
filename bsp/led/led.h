#ifndef __LED_H
#define __LED_H

#include "stm32f10x.h"

#define LED_GPIO_CLK    RCC_APB2Periph_GPIOC
#define LED_GPIO_PORT   GPIOC
#define LED_GPIO_PIN    GPIO_Pin_13

// LED低电平有效
#define LED_ACTIVE_LOW 0
// LED高电平有效
#define LED_ACTIVE_HIGH 1
// LED有效电平类型
#define LED_ACTIVE_TYPE LED_ACTIVE_LOW

void LED_Init();
void LED_On();
void LED_Off();
void LED_Toggle();

#endif
