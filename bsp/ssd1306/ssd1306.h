#ifndef __SSD1306_H
#define __SSD1306_H

#include "stm32f10x.h"
#include "soft_i2c.h"

#define SSD1306_ADDR        0x78

#define SSD1306_WIDTH       128
#define SSD1306_HEIGHT      64

typedef enum {
    SSD1306_BLACK = 0,
    SSD1306_WHITE = 1
} SSD1306_Color;

/* ---------- 地址 ---------- */
uint8_t SSD1306_IsPresent(uint8_t addr);    /* 探测 8 位地址是否有 ACK */
uint8_t SSD1306_SetAddress(uint8_t addr);   /* 有 ACK 才切换，返回 1=成功 */
uint8_t SSD1306_GetAddress(void);           /* 返回当前 8 位地址 */
uint8_t SSD1306_Detect(void);               /* 探测 SSD1306_ADDR，返回 1=找到 */

/* ---------- 基础通信 ---------- */
void SSD1306_WriteCmd(uint8_t cmd);
void SSD1306_WriteData(uint8_t dat);
void SSD1306_WriteDataBuffer(const uint8_t *buf, uint16_t len);

/* ---------- 生命周期 ---------- */
void SSD1306_Init(void);
void SSD1306_Deinit(void);

/* ---------- 显示控制 ---------- */
void SSD1306_DisplayOn(void);
void SSD1306_DisplayOff(void);
void SSD1306_SetContrast(uint8_t contrast);            /* 0~255 */

/* ---------- 帧缓冲与绘图 ---------- */
void SSD1306_UpdateScreen(void);                       /* 把显存刷到屏幕 */
void SSD1306_ClearBuffer(void);                        /* 只清显存，不刷屏 */
void SSD1306_Clear(void);                              /* 清显存并立即刷屏 */
void SSD1306_DrawPixel(int16_t x, int16_t y, SSD1306_Color color);
uint8_t SSD1306_GetPixel(int16_t x, int16_t y);
void SSD1306_DrawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                      SSD1306_Color color);
void SSD1306_DrawRect(int16_t x, int16_t y, uint8_t w, uint8_t h,
                      SSD1306_Color color);
void SSD1306_FillRect(int16_t x, int16_t y, uint8_t w, uint8_t h,
                      SSD1306_Color color);
void SSD1306_DrawCircle(int16_t cx, int16_t cy, uint8_t r, SSD1306_Color color);
void SSD1306_FillCircle(int16_t cx, int16_t cy, uint8_t r, SSD1306_Color color);

/* ---------- 文字（5x7 ASCII，y 为像素行，建议取 8 的倍数） ---------- */
void SSD1306_PutChar(int16_t x, int16_t y, char ch, SSD1306_Color color);
void SSD1306_Print(int16_t x, int16_t y, const char *str, SSD1306_Color color);
void SSD1306_Printf(int16_t x, int16_t y, SSD1306_Color color,
                    const char *fmt, ...);

/* ---------- 中文（16x16 点阵，字模来自 fonts.c） ---------- */
/* 显示单个汉字：x 列(0~112)，y 像素行(占 16 行) */
void SSD1306_DrawChinese(uint8_t x, uint8_t y, uint16_t unicode, SSD1306_Color color);
/* 显示 UTF-8 汉字串，如 SSD1306_PrintChinese(40,12,"蒋文怡",WHITE) */
void SSD1306_PrintChinese(uint8_t x, uint8_t y, const char *str, SSD1306_Color color);

#endif
