#include "at24c02.h"
#include "delay.h"

/* 写周期延时 */
#define AT24C02_WRITE_DELAY_MS   5

/* 字节写：START 地址 字地址 数据 STOP，写完等写周期 */
void AT24C02_WriteByte(uint8_t addr, uint8_t dat)
{
    Soft_I2C_Start();
    Soft_I2C_SendByte((AT24C02_ADDR7 << 1) | 0x00);
    Soft_I2C_WaitAck();
    Soft_I2C_SendByte(addr);
    Soft_I2C_WaitAck();
    Soft_I2C_SendByte(dat);
    Soft_I2C_WaitAck();
    Soft_I2C_Stop();

    Delay_ms(AT24C02_WRITE_DELAY_MS);
}

/* 随机读：先写字地址，再重复 START 发读地址 */
uint8_t AT24C02_ReadByte(uint8_t addr)
{
    uint8_t dat;

    Soft_I2C_Start();
    Soft_I2C_SendByte((AT24C02_ADDR7 << 1) | 0x00);
    Soft_I2C_WaitAck();
    Soft_I2C_SendByte(addr);
    Soft_I2C_WaitAck();

    Soft_I2C_Start();
    Soft_I2C_SendByte((AT24C02_ADDR7 << 1) | 0x01);
    Soft_I2C_WaitAck();
    dat = Soft_I2C_ReadByte(1);
    Soft_I2C_Stop();

    return dat;
}

void AT24C02_Write(uint8_t addr, const uint8_t *buf, uint8_t len)
{
    while (len--)
        AT24C02_WriteByte(addr++, *buf++);
}

void AT24C02_Read(uint8_t addr, uint8_t *buf, uint8_t len)
{
    while (len--)
        *buf++ = AT24C02_ReadByte(addr++);
}

uint8_t AT24C02_IsPresent(void)
{
    uint8_t ack;

    Soft_I2C_Start();
    Soft_I2C_SendByte((AT24C02_ADDR7 << 1) | 0x00);
    ack = Soft_I2C_WaitAck();
    Soft_I2C_Stop();

    return ack == 0;
}
