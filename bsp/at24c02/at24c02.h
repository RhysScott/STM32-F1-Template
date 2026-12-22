#ifndef __AT24C02_H
#define __AT24C02_H

#include "stm32f10x.h"
#include "soft_i2c.h"


#define AT24C02_ADDR7   0x50

/* 探测：1=有应答 */
uint8_t AT24C02_IsPresent(void);

/* 单字节写 / 读 */
void AT24C02_WriteByte(uint8_t addr, uint8_t dat);
uint8_t AT24C02_ReadByte(uint8_t addr);

/* 连续写 / 读 */
void AT24C02_Write(uint8_t addr, const uint8_t *buf, uint8_t len);
void AT24C02_Read(uint8_t addr, uint8_t *buf, uint8_t len);

#endif
