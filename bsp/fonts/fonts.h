#ifndef __FONTS_H
#define __FONTS_H

#include "stm32f10x.h"

/* ---------- ASCII 5x7 ---------- */
#define FONT_ASCII_WIDTH   5
#define FONT_ASCII_HEIGHT  7
#define FONT_ASCII_FIRST   0x20   /* 空格 */
#define FONT_ASCII_LAST    0x7E   /* ~ */

const uint8_t *Font_GetAscii5x7(char ch);

/* ---------- 中文 16x16 ---------- */
#define FONT_CN_WIDTH   16
#define FONT_CN_HEIGHT  16
#define FONT_CN_BYTES   32      /* 每字 32 字节（2 页 × 16 列） */

typedef struct {
    uint16_t unicode;
    const uint8_t data[FONT_CN_BYTES];
} FontChinese;

const uint8_t *Font_GetChinese(uint16_t unicode);

uint8_t Font_ChineseCount(void);

#endif
