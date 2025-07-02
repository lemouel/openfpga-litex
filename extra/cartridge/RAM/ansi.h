/*
 * Copyright (c) 2023, Noel Lemouel
 */

#ifndef __ANSI_H__
#define __ANSI_H__

#define MAX_SCREEN_X 33
#define MAX_SCREEN_Y 30

#define EOT	0x04	// 4
#define BS	0x08	// 8
#define ESC	0x1b	// 27

void DECSED(char *);
void CUP(char *);
void SGR(char *);

#endif   /* __ANSI_H__ */
