/*
 * Copyright (c) 2023-2025, Noel Lemouel
 */

#include <stddef.h>
#include <string.h>

#include "video.h"
#include "ansi.h"

static unsigned int atoi(char *s)
{
	unsigned int val = 0;

	while(1) {
		switch(*s) {
		case '0' ... '9':
			val *= 10, val += (*s - 0x30);
			break;
		default :
			return val;
		}
		s++;
	}
}

extern unsigned char x;
extern unsigned char y;

extern uint16_t color;

void DECSED(char *buf)	// Selective Erase in Display
{
	// CSI ? Ps J

	// Ps
	// represents the area of the display to erase, as follows:
	//
	// Ps 				Area Erased
	// 0 (default) 	From the cursor through the end of the display
	// 1 					From the beginning of the display through the cursor
	// 2 					The complete display

	if(buf[1] == 0x32) {	// complete display only...
		lcd_clear();
		x = 0; y = 0;
	}
}

void CUP(char *buf)	// Cursor Position
{
	// CSI Pl ; Pc H

	// Pl
	// is the number of the line to move to. If Pl is 0 or 1, then the cursor moves to line 1.

	// Pc
	// is the number of the column to move to. If Pc is 0 or 1, then the cursor moves to column 1.

	char *c = buf;
	unsigned int val;

	if(*c == '[') c++;

	val = atoi(c);
	y = (val) ? val - 1 : 0;

	while(*c && (*c != ',') && (*c != ';')) c++;

	if(!*c) return;

	val = atoi(c+1);
	x = (val) ? val - 1 : 0;

	if(x >= MAX_SCREEN_X) x = 0;
	if(y >= MAX_SCREEN_Y) y = 0;
}

void SGR(char *buf)	// Select Graphic Rendition
{
	// CSI Ps ; Ps ... m3

	char *c = buf;

	if(*c == '[') {
		if(*(c+1) == 'm') {
			color = RGB565_WHITE;	// all attributes off
			return;
		}
		c++;
	}

	int attribute = atoi(c);

	switch(attribute) {
		case 0:
		case 39:
			color = RGB565_WHITE;
			break;
		case 31:
			color = RGB565_RED;
			break;
		case 32:
			color = RGB565_GREEN;
			break;
		case 33:
			color = RGB565_YELLOW;
			break;
		case 34:
			color = RGB565_BLUE;
			break;
		case 35:
			color = RGB565_MAGENTA;
			break;
		case 36:
			color = RGB565_CYAN;
			break;
	}

	while(*c && (*c != ',') && (*c != ';')) c++;

	if(!*c) return; else SGR(c+1);
}
