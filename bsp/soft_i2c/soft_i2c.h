#ifndef __SOFT_I2C_H
#define __SOFT_I2C_H

#include "stm32f10x.h"


#define SOFT_I2C_DELAY_US       2


#define SOFT_I2C_SCL_GPIO_CLK   RCC_APB2Periph_GPIOB
#define SOFT_I2C_SCL_GPIO_PORT  GPIOB
#define SOFT_I2C_SCL_GPIO_PIN   GPIO_Pin_6

#define SOFT_I2C_SDA_GPIO_CLK   RCC_APB2Periph_GPIOB
#define SOFT_I2C_SDA_GPIO_PORT  GPIOB
#define SOFT_I2C_SDA_GPIO_PIN   GPIO_Pin_7

#define SOFT_I2C_SCL_H()     GPIO_SetBits(SOFT_I2C_SCL_GPIO_PORT, SOFT_I2C_SCL_GPIO_PIN)
#define SOFT_I2C_SCL_L()     GPIO_ResetBits(SOFT_I2C_SCL_GPIO_PORT, SOFT_I2C_SCL_GPIO_PIN)
#define SOFT_I2C_SDA_H()     GPIO_SetBits(SOFT_I2C_SDA_GPIO_PORT, SOFT_I2C_SDA_GPIO_PIN)
#define SOFT_I2C_SDA_L()     GPIO_ResetBits(SOFT_I2C_SDA_GPIO_PORT, SOFT_I2C_SDA_GPIO_PIN)
#define SOFT_I2C_SDA_READ()  GPIO_ReadInputDataBit(SOFT_I2C_SDA_GPIO_PORT, SOFT_I2C_SDA_GPIO_PIN)

/* SDA 方向切换：直接改 CRL/CRH 模式位（0x3 推挽输出 / 0x8 上拉输入） */
#define SDA_PIN_NUM    __builtin_ctz(SOFT_I2C_SDA_GPIO_PIN)
#define SDA_CFG_REG    ((SDA_PIN_NUM < 8) ? &SOFT_I2C_SDA_GPIO_PORT->CRL \
                                          : &SOFT_I2C_SDA_GPIO_PORT->CRH)
#define SDA_CFG_SHIFT  ((SDA_PIN_NUM & 7) * 4)
#define SDA_OUT()  do { *SDA_CFG_REG = (*SDA_CFG_REG & ~(0xF << SDA_CFG_SHIFT)) | (0x3 << SDA_CFG_SHIFT); } while(0)
#define SDA_IN()   do { *SDA_CFG_REG = (*SDA_CFG_REG & ~(0xF << SDA_CFG_SHIFT)) | (0x8 << SDA_CFG_SHIFT); } while(0)

void Soft_I2C_Init(void);
void Soft_I2C_Start(void);
void Soft_I2C_Stop(void);
u8 Soft_I2C_WaitAck(void);
void Soft_I2C_SendAck(void);
void Soft_I2C_SendNack(void);
void Soft_I2C_SendByte(u8 dat);
u8 Soft_I2C_ReadByte(u8 ack);

/* 高速连续发送：无 ACK 检测、精简时序，专供刷显存用 */
void Soft_I2C_StartFast(void);
void Soft_I2C_SendByteFast(u8 dat);
void Soft_I2C_StopFast(void);

#endif
