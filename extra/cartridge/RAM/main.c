/*
 * Copyright (c) 2025, Noel Lemouel
 * All rights reserved.
 */

#include <stddef.h>

#include "rv32.h"
#include "video.h"
#include "terminal.h"

#include "crc32.h"

#define CLOCK 57120000

extern void *MT;

static uint64_t timer;

/*
	A spurious timer interrupt might occur if an interrupt handler increments  mtimecmp then 
	immediately returns, because MTIP might not yet have fallen in the interim. All software 
	should be written to assume this event is possible, but most software should assume this 
	event is extremely unlikely. It is almost always more performant to incur an occasional 
	spurious timer interrupt than to poll MTIP until it falls.
*/

static volatile int tick;

void __attribute__ ((interrupt ("machine"))) trap(void)
{
	timer += CLOCK / 20;	// 50ms

	*(uint32_t *)0xF0014000 = (uint32_t)(timer & 0xffffffff);
	*(uint32_t *)0xF0014004 = (uint32_t)(timer >> 32);

	tick++;

	while(csrr(mip) & 0x80);	// no logic to handle spurious...
}

#define ROM_BANK_SIZE 16*1024

int main(void)
{
	video_DMA_enable();
	lcd_clear();

	puts("RV32 openFPGA");

	// https://sifive.cdn.prismic.io/sifive/0d163928-2128-42be-a75a-464df65e04e0_sifive-interrupt-cookbook.pdf

	// mtvec
	// BASE[XLEN-1:2] | MODE [1:0]

	csrw(mtvec, (uint32_t)&MT);
	csrw(mstatus, 0x8);

	// mtimecmp MMIO @ base + 4000h /  mtime MMIO @ base + BFF8h

	uint32_t L, H;

	L = *(uint32_t *)0xF001BFF8;	// mtime L
	H = *(uint32_t *)0xF001BFFC;	// mtime H
	timer = (uint64_t)H << 32 | L;
	timer += CLOCK / 20;

	*(uint32_t *)0xF0014000 = (uint32_t)(timer & 0xffffffff);
	*(uint32_t *)0xF0014004 = (uint32_t)(timer >> 32);

	while(csrr(mip) & 0x80);

	csrw(mie, 0x80);

	// ROM

	uint32_t crc;

	uint8_t ROM = *(volatile uint8_t *)0xC0000148;

	int counter = 0;

	uint32_t progress = 0;

	if(ROM <= 0x7) {

		int i;

		volatile void *bank = (volatile void *)0xC0000000;
		crc = crc32(0, (const void *)bank, (size_t)ROM_BANK_SIZE);

		progress += ROM_BANK_SIZE;

		bank = (volatile void *)0xC0004000;

		for(i=1; i<(1 << (ROM+1)); i++) {
			*(volatile uint8_t *)0xC0002000 = i;
			crc = crc32(crc, (const void *)bank, (size_t)ROM_BANK_SIZE);
			progress += ROM_BANK_SIZE;
			puts("\e[3;1H\e[0m@"); printhex(progress); puts("  ");
		}

		puts("\e[3;1HROM : "); printhex(crc);
	} else {
		puts("\e[3;1HROM : ?");
	}

	// idle...

	int a = 0;
	int b = -1;

	const char const wheel[] = {'|', '/', '-', '\\'};

	int i = 0;

	for(;;) {
		if(a > b) {
			if(!(a%4)) {
				puts("\e[1;33H\e[35m");
				putchar(wheel[i&3]); i++;
			}
			b = a; 
		}
		a = tick;

		asm volatile("wfi");
	}

	return 0;
}
