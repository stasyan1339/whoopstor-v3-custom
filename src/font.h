/* 5x7 font. ASCII plus Cyrillic А..Я (CP1251). Cell = 6x8 with spacing. */
#ifndef FONT_H
#define FONT_H
#include "compat.h"
#define FONT_FIRST 0x20
#define FONT_LAST  0x5A
#define FONT_RU_FIRST 0xC0
#define FONT_RU_LAST  0xDF
#define FONT_ASCII_COUNT (FONT_LAST - FONT_FIRST + 1)
#define FONT_TILDE_INDEX (FONT_ASCII_COUNT + FONT_RU_LAST - FONT_RU_FIRST + 1)
#define FONT_COUNT (FONT_TILDE_INDEX + 1)
#define FONT_INDEX(c) ((c) >= FONT_RU_FIRST && (c) <= FONT_RU_LAST ? FONT_ASCII_COUNT + (c) - FONT_RU_FIRST : \
                       (c) >= FONT_FIRST && (c) <= FONT_LAST ? (c) - FONT_FIRST : (c) == '~' ? FONT_TILDE_INDEX : 0)
#define FONT_W     6
#define FONT_H_PX  8
#ifdef __SDCC
extern const __code uint8_t font5x7[];
#else
extern const uint8_t font5x7[];
#endif
#endif
