/*
 * Copyright (c) 2025, Noel Lemouel
 */

#include <stdint.h>
#include <string.h>

#include "terminal.h"
#include "ansi.h"
#include "video.h"

static void litex_uart_putchar(const char c)
{
	volatile litex_uart_t *uart = (litex_uart_t *)UART_BASE_ADDRESS;

	while(uart->txfull); uart->rxtx = c;
}

#ifdef VT
unsigned char x = 0;
unsigned char y = 0;

uint16_t color = RGB565_WHITE;
#endif

// non POSIX compliant / int putchar(int c);
void putchar(const char c)
{
#ifdef VT
	static char buf[32];

	static int i, seq = 0;

	switch(c) {
		case ESC:
			memset((void *)buf, 0, sizeof(buf)); i=0;
			seq = 1;
			return;
		case BS:
			if(x > 0) x--;
			return;
		case '\n':
			x = 0;	// UNIX
			y++; if(y > MAX_SCREEN_Y) y = 0;
			return;
		case '\r':
			x = 0;
			return;
		case '\t':
			x+=8-(x%8);
			return;
	}

	if(seq) {

		buf[i] = c; i++;

		switch(c) {
			case 'H':
				buf[i] = 0; seq = 0; CUP(buf);
				break;
			case 'J':
				buf[i] = 0; seq = 0; DECSED(buf);
				break;
			case 'j':
				buf[i] = 0; seq = 0; CUP(buf);
				break;
			case 'm':
				buf[i] = 0; seq = 0; SGR(buf);
				break;
		}
	} else {
		lcd_blit_font_8x8_rgb565(x, y, c, color);
		x++; if(x == MAX_SCREEN_X) {
			x = 0; y++; if(y == MAX_SCREEN_Y) y = 0;
		}
	}
#else
	litex_uart_putchar(c);
#endif
}

void puts(const char *s) {
	while(*s) {
		putchar(*s); s++;
	}
}

void printhex(unsigned int val)
{
	char str[32];
	char *p = str;

	if(!val) {
		*p = '0'; *(p+1) = '\0'; goto done;
	}

	while(val) {
		char a = (val%16);
		*(p++) = (a < 10) ? 0x30+a : 0x41+a-10; 
		val = val >> 4;
	}

	*p = '\0';

	char *rev = str; p--;

	while(rev < p) {
		char c;
		c = *rev, *rev++ = *p, *p-- = c;
	}

done:

	puts((const char *)str);
}

int printf(const char *fmt, ...)
{
	int ret;

	static char buf[512];

	va_list args;

	va_start (args, fmt);

	ret = vsprintf (buf, fmt, args);

	va_end (args);

	puts(buf);

	return ret;
}
