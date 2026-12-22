#include "soft_i2c.h"
#include "delay.h"

/* 时序延时 */
#define Soft_I2C_Delay()    Delay_us(SOFT_I2C_DELAY_US)

/* 高速刷屏延时：2us 半周期 */
#define I2C_FAST_DELAY()    Delay_us(2)

void Soft_I2C_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    Delay_Init();   /* 延时模块初始化 */

    RCC_APB2PeriphClockCmd(SOFT_I2C_SCL_GPIO_CLK, ENABLE);
    RCC_APB2PeriphClockCmd(SOFT_I2C_SDA_GPIO_CLK, ENABLE);

    /* SCL 推挽输出 */
    GPIO_InitStructure.GPIO_Pin = SOFT_I2C_SCL_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(SOFT_I2C_SCL_GPIO_PORT, &GPIO_InitStructure);

    /* SDA 推挽输出（方向切换用 SDA_OUT/SDA_IN 宏改 CRL 位） */
    SDA_OUT();

    /* 空闲时 SCL、SDA 都是高电平 */
    SOFT_I2C_SCL_H();
    SOFT_I2C_SDA_H();
}

/* 起始信号：SCL 高期间 SDA 由高变低 */
void Soft_I2C_Start(void)
{
    SDA_OUT();
    SOFT_I2C_SDA_H();
    Soft_I2C_Delay();
    SOFT_I2C_SCL_H();
    Soft_I2C_Delay();
    SOFT_I2C_SDA_L();
    Soft_I2C_Delay();
    SOFT_I2C_SCL_L();
    Soft_I2C_Delay();
}

/* 停止信号：SCL 高期间 SDA 由低变高 */
void Soft_I2C_Stop(void)
{
    SDA_OUT();
    SOFT_I2C_SDA_L();
    Soft_I2C_Delay();
    SOFT_I2C_SCL_H();
    Soft_I2C_Delay();
    SOFT_I2C_SDA_H();
    Soft_I2C_Delay();
}

/* 等待应答：SCL 拉高后读 SDA，低=ACK */
uint8_t Soft_I2C_WaitAck(void)
{
    uint8_t ack = 1;

    SDA_IN();
    SOFT_I2C_SCL_H();
    Soft_I2C_Delay();
    if (SOFT_I2C_SDA_READ() == 0)
        ack = 0;
    SOFT_I2C_SCL_L();
    Soft_I2C_Delay();
    SDA_OUT();

    return ack;
}

void Soft_I2C_SendAck(void)
{
    SDA_OUT();
    SOFT_I2C_SDA_L();
    Soft_I2C_Delay();
    SOFT_I2C_SCL_H();
    Soft_I2C_Delay();
    SOFT_I2C_SCL_L();
    Soft_I2C_Delay();
}

void Soft_I2C_SendNack(void)
{
    SDA_OUT();
    SOFT_I2C_SDA_H();
    Soft_I2C_Delay();
    SOFT_I2C_SCL_H();
    Soft_I2C_Delay();
    SOFT_I2C_SCL_L();
    Soft_I2C_Delay();
}

/* 发送一个字节，高位先发；每 bit 4 次延时（对齐文章时序） */
void Soft_I2C_SendByte(uint8_t dat)
{
    uint8_t i;

    SDA_OUT();
    for (i = 0; i < 8; i++)
    {
        SOFT_I2C_SCL_L();
        Soft_I2C_Delay();

        if (dat & 0x80)
            SOFT_I2C_SDA_H();
        else
            SOFT_I2C_SDA_L();
        Soft_I2C_Delay();

        SOFT_I2C_SCL_H();
        Soft_I2C_Delay();

        SOFT_I2C_SCL_L();
        Soft_I2C_Delay();

        dat <<= 1;
    }
}

uint8_t Soft_I2C_ReadByte(uint8_t ack)
{
    uint8_t i, dat = 0;

    SDA_IN();
    for (i = 0; i < 8; i++)
    {
        SOFT_I2C_SCL_L();
        Soft_I2C_Delay();
        SOFT_I2C_SCL_H();
        Soft_I2C_Delay();

        dat <<= 1;
        if (SOFT_I2C_SDA_READ())
            dat |= 0x01;
    }
    SOFT_I2C_SCL_L();

    if (ack == 0)
        Soft_I2C_SendAck();
    else
        Soft_I2C_SendNack();

    return dat;
}

/* ==================== 高速刷屏专用 ==================== */

void Soft_I2C_StartFast(void)
{
    SDA_OUT();
    SOFT_I2C_SDA_H();
    SOFT_I2C_SCL_H();
    I2C_FAST_DELAY();
    SOFT_I2C_SDA_L();
    I2C_FAST_DELAY();
    SOFT_I2C_SCL_L();
}

void Soft_I2C_StopFast(void)
{
    SDA_OUT();
    SOFT_I2C_SDA_L();
    SOFT_I2C_SCL_H();
    I2C_FAST_DELAY();
    SOFT_I2C_SDA_H();
}

/* 高速发送一字节：每 bit 2 次延时，保留第 9 个 ACK 时钟但不检测 */
void Soft_I2C_SendByteFast(uint8_t dat)
{
    uint8_t i;
    SDA_OUT();
    for (i = 0; i < 8; i++)
    {
        SOFT_I2C_SCL_L();
        if (dat & 0x80)
            SOFT_I2C_SDA_H();
        else
            SOFT_I2C_SDA_L();
        I2C_FAST_DELAY();
        SOFT_I2C_SCL_H();
        I2C_FAST_DELAY();
        dat <<= 1;
    }
    /* 第 9 个时钟周期（ACK）：释放 SDA，产生 SCL 脉冲，不读应答 */
    SOFT_I2C_SCL_L();
    SOFT_I2C_SDA_H();       /* 释放总线，从机可拉低应答 */
    I2C_FAST_DELAY();
    SOFT_I2C_SCL_H();
    I2C_FAST_DELAY();
    SOFT_I2C_SCL_L();
}
