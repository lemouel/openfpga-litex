/*
 * Copyright (c) 2018-2025, Noel Lemouel
 */

#ifndef __VIDEO_H__
#define __VIDEO_H__

#include <stdint.h>
#include <svd.h>

#define RGB565_WHITE 0xffff
#define RGB565_BLACK 0x0000

#define RGB565_RED 0xf800
#define RGB565_GREEN 0x07e0
#define RGB565_BLUE 0x001f
#define RGB565_YELLOW 0xffe0
#define RGB565_CYAN 0x57ff
#define RGB565_MAGENTA 0xfabf

void video_DMA_enable(void);

void lcd_clear(void);
void lcd_blit_font_8x8_rgb565(uint8_t, uint8_t, char, uint16_t);

#endif /* __VIDEO_H__ */
