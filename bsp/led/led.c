#include "led.h"

void LED_Init() {
    RCC_APB2PeriphClockCmd(LED_GPIO_CLK, ENABLE);

    GPIO_InitTypeDef gpioInit;
    gpioInit.GPIO_Mode = GPIO_Mode_Out_PP;
    gpioInit.GPIO_Pin = LED_GPIO_PIN;
    gpioInit.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_GPIO_PORT, &gpioInit);

    #if (LED_ACTIVE_TYPE == LED_ACTIVE_LOW)
        GPIO_SetBits(LED_GPIO_PORT, LED_GPIO_PIN);
    #else
        GPIO_ResetBits(LED_GPIO_PORT, LED_GPIO_PIN);
    #endif
}

void LED_On() {
    #if (LED_ACTIVE_TYPE == LED_ACTIVE_LOW)
        GPIO_ResetBits(LED_GPIO_PORT, LED_GPIO_PIN);
    #else
        GPIO_SetBits(LED_GPIO_PORT, LED_GPIO_PIN);
    #endif
}

void LED_Off() {
    #if (LED_ACTIVE_TYPE == LED_ACTIVE_LOW)
        GPIO_SetBits(LED_GPIO_PORT, LED_GPIO_PIN);
    #else
        GPIO_ResetBits(LED_GPIO_PORT, LED_GPIO_PIN);
    #endif
}

void LED_Toggle() {
    if (GPIO_ReadOutputDataBit(LED_GPIO_PORT, LED_GPIO_PIN)) {
        GPIO_ResetBits(LED_GPIO_PORT, LED_GPIO_PIN);
    } else {
        GPIO_SetBits(LED_GPIO_PORT, LED_GPIO_PIN);
    }
}
