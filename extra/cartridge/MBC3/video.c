/*
 * Copyright (c) 2018-2025, Noel Lemouel
 */

#include <stdint.h>
#include <string.h>

#include "video.h"
#include "font_8x8.c"

#define FRAMEBUFFER_DMA_BASE 0x43fc0000	// 64MiB - 256kiB

void video_DMA_enable(void)
{
	/* FRAMEBUFFER DMA */

	*(volatile unsigned int *)(VIDEO_FRAMEBUFFER) = FRAMEBUFFER_DMA_BASE;

	*(volatile unsigned int *)(VIDEO_FRAMEBUFFER + 0x8) = 1;
	*(volatile unsigned int *)(VIDEO_FRAMEBUFFER + 0x10) = 1;
}

void lcd_clear(void)
{
	memset((void *)FRAMEBUFFER_DMA_BASE, 0, VIDEO_FRAMEBUFFER_HRES*VIDEO_FRAMEBUFFER_VRES*(VIDEO_FRAMEBUFFER_DEPTH/8));
}

void lcd_blit_font_8x8_rgb565(uint8_t x, uint8_t y, char c, uint16_t color)
{
	// 8x8 grid

	uint32_t i, j;
	uint16_t *pixel = (uint16_t *)FRAMEBUFFER_DMA_BASE;

	for(i=0; i<8; i++) {
		for(j=0; j<8; j++) {
			pixel[((x*8) + j) + (((y*8)+i)*VIDEO_FRAMEBUFFER_HRES)] = ((fontdata_8x8[(c*8)+i] << j) & 0x80) ? color : RGB565_BLACK;
		}
	}
}
