/*
 * Copyright (c) 2025, Noel Lemouel
 */

#ifndef __TERMINAL_H__
#define __TERMINAL_H__

#include <stdint.h>
#include <stdarg.h>

// litex/pocket.svd for SoC definition
// LiteX UART @ 0xF000_5800

#define UART_BASE_ADDRESS 0xF0005800

typedef struct __attribute__((packed, aligned(4))) {
	uint32_t rxtx;
	uint32_t txfull;
	uint32_t rxempty;
	uint32_t ev_status;
	uint32_t ev_pending;
	uint32_t ev_enable;
} litex_uart_t;

void putchar(const char);
void puts(const char *);
void printhex(unsigned int);

int vsprintf(char *, const char *, va_list);

int printf (const char *, ...);

#endif /* __TERMINAL_H__ */
