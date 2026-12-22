#include "ssd1306.h"
#include "fonts.h"
#include <string.h>
#include <stdarg.h>
#include <stdio.h>



/* 显存：8 页 × 128 列，每字节 8 行像素（LSB = 顶行） */
static uint8_t SSD1306_Buffer[SSD1306_WIDTH * SSD1306_HEIGHT / 8];

/* 当前 8 位地址（含 R/W 位）：Init 时探测，也可运行时切换 */
static uint8_t SSD1306_Addr = SSD1306_ADDR;

/* ==================== 地址 ==================== */

/* 探测某个 8 位地址（含 R/W 位）是否有设备应答 */
uint8_t SSD1306_IsPresent(uint8_t addr)
{
    uint8_t ack;

    Soft_I2C_Start();
    Soft_I2C_SendByte(addr);
    ack = Soft_I2C_WaitAck();   /* 0 = 收到 ACK */
    Soft_I2C_Stop();

    return ack == 0;
}

uint8_t SSD1306_SetAddress(uint8_t addr)
{
    if (!SSD1306_IsPresent(addr))
        return 0;

    SSD1306_Addr = addr;
    return 1;
}

uint8_t SSD1306_GetAddress(void)
{
    return SSD1306_Addr;
}

uint8_t SSD1306_Detect(void)
{
    if (SSD1306_IsPresent(SSD1306_ADDR))
    {
        SSD1306_Addr = SSD1306_ADDR;
        return 1;
    }
    return 0;
}

/* ==================== 基础通信 ==================== */

/* I2C 写命令 */
void SSD1306_WriteCmd(uint8_t cmd)
{
    Soft_I2C_Start();
    Soft_I2C_SendByte(SSD1306_Addr);
    Soft_I2C_WaitAck();
    Soft_I2C_SendByte(0x00);
    Soft_I2C_WaitAck();
    Soft_I2C_SendByte(cmd);
    Soft_I2C_WaitAck();
    Soft_I2C_Stop();
}

/* I2C 写显示数据 */
void SSD1306_WriteData(uint8_t dat)
{
    Soft_I2C_Start();
    Soft_I2C_SendByte(SSD1306_Addr);
    Soft_I2C_WaitAck();
    Soft_I2C_SendByte(0x40);
    Soft_I2C_WaitAck();
    Soft_I2C_SendByte(dat);
    Soft_I2C_WaitAck();
    Soft_I2C_Stop();
}

/* 一次事务连续写显示数据（刷屏用） */
void SSD1306_WriteDataBuffer(const uint8_t *buf, uint16_t len)
{
    if (buf == 0 || len == 0)
        return;

    Soft_I2C_Start();
    Soft_I2C_SendByte(SSD1306_Addr);
    Soft_I2C_WaitAck();
    Soft_I2C_SendByte(0x40);
    Soft_I2C_WaitAck();
    while (len--)
    {
        Soft_I2C_SendByte(*buf++);
        Soft_I2C_WaitAck();
    }
    Soft_I2C_Stop();
}

/* ==================== 显示控制 ==================== */

void SSD1306_DisplayOn(void)
{
    SSD1306_WriteCmd(0xAF);
}

void SSD1306_DisplayOff(void)
{
    SSD1306_WriteCmd(0xAE);
}

void SSD1306_SetContrast(uint8_t contrast)
{
    SSD1306_WriteCmd(0x81);
    SSD1306_WriteCmd(contrast);
}

/* ==================== 帧缓冲与绘图 ==================== */

void SSD1306_ClearBuffer(void)
{
    memset(SSD1306_Buffer, 0, sizeof(SSD1306_Buffer));
}

/* 把整块显存刷到屏幕（8 页 × 128 字节） */
void SSD1306_UpdateScreen(void)
{
    uint8_t page;
    for (page = 0; page < (SSD1306_HEIGHT / 8); page++)
    {
        SSD1306_WriteCmd(0xB0 + page); /* 设置页地址 */
        SSD1306_WriteCmd(0x00);        /* 列低 4bit */
        SSD1306_WriteCmd(0x10);        /* 列高 4bit */
        SSD1306_WriteDataBuffer(&SSD1306_Buffer[page * SSD1306_WIDTH],
                                SSD1306_WIDTH);
    }
}

void SSD1306_Clear(void)
{
    SSD1306_ClearBuffer();
    SSD1306_UpdateScreen();
}

void SSD1306_DrawPixel(int16_t x, int16_t y, SSD1306_Color color)
{
    uint8_t page, mask;

    if (x < 0 || x >= SSD1306_WIDTH || y < 0 || y >= SSD1306_HEIGHT)
        return;

    page = (uint8_t)(y >> 3);
    mask = (uint8_t)(1U << (y & 7));

    if (color == SSD1306_WHITE)
        SSD1306_Buffer[page * SSD1306_WIDTH + x] |= mask;
    else
        SSD1306_Buffer[page * SSD1306_WIDTH + x] &= (uint8_t)~mask;
}

uint8_t SSD1306_GetPixel(int16_t x, int16_t y)
{
    if (x < 0 || x >= SSD1306_WIDTH || y < 0 || y >= SSD1306_HEIGHT)
        return 0;

    return (SSD1306_Buffer[(uint8_t)(y >> 3) * SSD1306_WIDTH + x] >>
            (y & 7)) & 0x01;
}

/* Bresenham 画线 */
void SSD1306_DrawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                      SSD1306_Color color)
{
    int16_t dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int16_t dy = y1 > y0 ? y1 - y0 : y0 - y1;
    int16_t sx = x0 < x1 ? 1 : -1;
    int16_t sy = y0 < y1 ? 1 : -1;
    int16_t err = dx - dy;
    int16_t e2;

    for (;;)
    {
        SSD1306_DrawPixel(x0, y0, color);
        if (x0 == x1 && y0 == y1)
            break;
        e2 = (int16_t)(2 * err);
        if (e2 > -dy) { err = (int16_t)(err - dy); x0 += sx; }
        if (e2 <  dx) { err = (int16_t)(err + dx); y0 += sy; }
    }
}

void SSD1306_DrawRect(int16_t x, int16_t y, uint8_t w, uint8_t h,
                      SSD1306_Color color)
{
    int16_t x2 = (int16_t)(x + w) - 1;
    int16_t y2 = (int16_t)(y + h) - 1;

    SSD1306_DrawLine(x, y, x2, y, color);
    SSD1306_DrawLine(x2, y, x2, y2, color);
    SSD1306_DrawLine(x2, y2, x, y2, color);
    SSD1306_DrawLine(x, y2, x, y, color);
}

void SSD1306_FillRect(int16_t x, int16_t y, uint8_t w, uint8_t h,
                      SSD1306_Color color)
{
    int16_t row;
    for (row = y; row < (int16_t)(y + h); row++)
        SSD1306_DrawLine(x, row, (int16_t)(x + w) - 1, row, color);
}

/* 中点画圆 */
void SSD1306_DrawCircle(int16_t cx, int16_t cy, uint8_t r, SSD1306_Color color)
{
    int16_t x = r, y = 0, err = 0;

    while (x >= y)
    {
        SSD1306_DrawPixel(cx + x, cy + y, color);
        SSD1306_DrawPixel(cx + y, cy + x, color);
        SSD1306_DrawPixel(cx - y, cy + x, color);
        SSD1306_DrawPixel(cx - x, cy + y, color);
        SSD1306_DrawPixel(cx - x, cy - y, color);
        SSD1306_DrawPixel(cx - y, cy - x, color);
        SSD1306_DrawPixel(cx + y, cy - x, color);
        SSD1306_DrawPixel(cx + x, cy - y, color);

        y++;
        err += 1 + 2 * y;
        if (2 * (err - x) + 1 > 0)
        {
            x--;
            err += 1 - 2 * x;
        }
    }
}

void SSD1306_FillCircle(int16_t cx, int16_t cy, uint8_t r, SSD1306_Color color)
{
    int16_t y;
    for (y = -r; y <= (int16_t)r; y++)
    {
        int16_t span = (int16_t)r - (int16_t)y * y / (int16_t)r;
        SSD1306_DrawLine(cx - span, cy + y, cx + span, cy + y, color);
    }
}

/* ==================== 文字 ==================== */

void SSD1306_PutChar(int16_t x, int16_t y, char ch, SSD1306_Color color)
{
    uint8_t col, row;
    const uint8_t *glyph;

    glyph = Font_GetAscii5x7(ch);
    if (glyph == 0)
        return;

    for (col = 0; col < 5; col++)
    {
        for (row = 0; row < 7; row++)
        {
            if ((glyph[col] >> row) & 0x01)
                SSD1306_DrawPixel(x + col, y + row, color);
        }
    }
}

/* 打印字符串，支持 \n 换行、\r 回车；超出右边界自动换行 */
void SSD1306_Print(int16_t x, int16_t y, const char *str, SSD1306_Color color)
{
    int16_t startX = x;

    if (str == 0)
        return;

    while (*str)
    {
        char ch = *str++;
        if (ch == '\n')
        {
            x = startX;
            y += 8;
        }
        else if (ch == '\r')
        {
            x = startX;
        }
        else
        {
            if (x + 6 > SSD1306_WIDTH)
            {
                x = startX;
                y += 8;
            }
            if (y + 8 > SSD1306_HEIGHT)
                break;
            SSD1306_PutChar(x, y, ch, color);
            x += 6;
        }
    }
}

void SSD1306_Printf(int16_t x, int16_t y, SSD1306_Color color,
                    const char *fmt, ...)
{
    char buf[128];
    va_list args;

    if (fmt == 0)
        return;

    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    SSD1306_Print(x, y, buf, color);
}

/* ==================== 中文显示 ==================== */

/* 显示单个 16x16 汉字 */
void SSD1306_DrawChinese(uint8_t x, uint8_t y, uint16_t unicode, SSD1306_Color color)
{
    const uint8_t *font = Font_GetChinese(unicode);
    uint8_t col, bit, page;

    if (font == 0 || x > SSD1306_WIDTH - 16 || y > SSD1306_HEIGHT - 16)
        return;

    for (page = 0; page < 2; page++)
    {
        for (col = 0; col < 16; col++)
        {
            uint8_t byte = font[page * 16 + col];
            for (bit = 0; bit < 8; bit++)
            {
                if (byte & (1 << bit))
                    SSD1306_DrawPixel(x + col, y + page * 8 + bit, color);
            }
        }
    }
}

/* 从 UTF-8 字符串取下一个码点 */
static uint16_t UTF8_NextCodepoint(const char **p)
{
    const uint8_t *s = (const uint8_t *)*p;
    uint8_t c = s[0];
    uint16_t cp;

    if (c < 0x80)            /* 0xxxxxxx: ASCII */
    {
        *p += 1;
        return c;
    }
    if ((c & 0xE0) == 0xC0)  /* 110xxxxx 10xxxxxx: 2 字节 */
    {
        if ((s[1] & 0xC0) != 0x80) { *p += 1; return 0; }
        cp = ((uint16_t)(c & 0x1F) << 6) | (s[1] & 0x3F);
        *p += 2;
        return cp;
    }
    if ((c & 0xF0) == 0xE0)  /* 1110xxxx 10xxxxxx 10xxxxxx: 3 字节（常用汉字） */
    {
        if ((s[1] & 0xC0) != 0x80 || (s[2] & 0xC0) != 0x80) { *p += 1; return 0; }
        cp = ((uint16_t)(c & 0x0F) << 12) |
             ((uint16_t)(s[1] & 0x3F) << 6) |
             (s[2] & 0x3F);
        *p += 3;
        return cp;
    }

    /* 4 字节及以上（超出 BMP），跳过 */
    *p += 1;
    return 0;
}

/* 显示 UTF-8 汉字串，每个字占 16 列，超宽自动换行 */
void SSD1306_PrintChinese(uint8_t x, uint8_t y, const char *str, SSD1306_Color color)
{
    const char *p = str;
    uint16_t cp;

    if (str == 0)
        return;

    while (*p)
    {
        cp = UTF8_NextCodepoint(&p);
        if (cp == 0)
            continue;

        if (x + 16 > SSD1306_WIDTH)
        {
            x = 0;
            y += 16;
        }
        if (y + 16 > SSD1306_HEIGHT)
            break;

        SSD1306_DrawChinese(x, y, cp, color);
        x += 16;
    }
}

/* ==================== 初始化 ==================== */

/* SSD1306 标准初始化序列（128x64 / 128x32） */
void SSD1306_Init(void)
{
    Soft_I2C_Init();    /* 软件 I2C */

    SSD1306_Detect();   /* 探测 SSD1306_ADDR；找不到仍按默认地址发 */

    SSD1306_DisplayOff();                 /* 0xAE */

    SSD1306_WriteCmd(0xD5);               /* 时钟分频 / 振荡器频率 */
    SSD1306_WriteCmd(0x80);

    SSD1306_WriteCmd(0xA8);               /* MUX 复用比率 */
#if (SSD1306_HEIGHT == 32)
    SSD1306_WriteCmd(0x1F);              /* 32 行：0.91 寸 128x32 */
#else
    SSD1306_WriteCmd(0x3F);              /* 64 行：0.96 寸 128x64 */
#endif

    SSD1306_WriteCmd(0xD3);               /* 显示偏移 */
    SSD1306_WriteCmd(0x00);

    SSD1306_WriteCmd(0x40);               /* 显示起始行 = 0 */

    SSD1306_WriteCmd(0xA1);               /* 段重映射，0x00 起 */
    SSD1306_WriteCmd(0xC8);               /* COM 扫描方向，从下往上 */

    SSD1306_WriteCmd(0xDA);               /* COM 硬件配置 */
#if (SSD1306_HEIGHT == 32)
    SSD1306_WriteCmd(0x02);              /* 32 行：非交替 COM */
#else
    SSD1306_WriteCmd(0x12);              /* 64 行：交替 COM */
#endif

    SSD1306_WriteCmd(0x81);               /* 对比度 */
    SSD1306_WriteCmd(0xCF);

    SSD1306_WriteCmd(0xD9);               /* 预充电周期 */
    SSD1306_WriteCmd(0xF1);

    SSD1306_WriteCmd(0xDB);               /* VCOMH 取消选择电平 */
    SSD1306_WriteCmd(0x30);

    SSD1306_WriteCmd(0xA4);               /* 正常显示（跟随显存，非全亮） */
    SSD1306_WriteCmd(0xA6);               /* 非反色 */

    /* 使能内部电荷泵（否则屏幕不亮） */
    SSD1306_WriteCmd(0x8D);
    SSD1306_WriteCmd(0x14);

    SSD1306_ClearBuffer();                /* 先清显存，避免上电残留 */
    SSD1306_Clear();                      /* 刷黑屏 */
    SSD1306_DisplayOn();                  /* 0xAF */
}

void SSD1306_Deinit(void)
{
    SSD1306_DisplayOff();
}

/* 演示：一次性展示文字、矩形、直线、圆，验证通信与绘图 */
void SSD1306_Test(void)
{
    SSD1306_Clear();
    SSD1306_PrintChinese(40, 0, "蒋文怡", SSD1306_WHITE);        /* 居中显示姓名 */
    SSD1306_Print(0, 20, "SSD1306 OLED", SSD1306_WHITE);
    SSD1306_DrawRect(0, 30, 128, 14, SSD1306_WHITE);
    SSD1306_DrawCircle(30, 52, 10, SSD1306_WHITE);
    SSD1306_FillCircle(90, 52, 9, SSD1306_WHITE);
    SSD1306_Printf(0, 56, SSD1306_WHITE, "addr=0x%02X", SSD1306_Addr);
    SSD1306_UpdateScreen();
}
