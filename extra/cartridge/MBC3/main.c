/*
 * Copyright (c) 2025, Noel Lemouel
 * All rights reserved.
 */

#include <stddef.h>
#include <string.h>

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

static uint32_t poll_pad(void)
{
	static uint32_t a;

	volatile uint32_t b = *(volatile uint8_t *)APF_INPUT;

	uint32_t pad = a ^ b; a = b;

	// printf("\e[30;1H%08X\r", b);

	return (pad & b);
}

#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))

#define ROM_BANK_SIZE 16*1024

int main(void)
{
	video_DMA_enable();
	lcd_clear();

	puts("RV32 openFPGA");

	// probe, $0104-$0133 - Nintendo logo

	const uint8_t const logo[] = {
		0xCE, 0xED, 0x66, 0x66, 0xCC, 0x0D, 0x00, 0x0B, 0x03, 0x73, 0x00, 0x83, 0x00, 0x0C, 0x00, 0x0D,
		0x00, 0x08, 0x11, 0x1F, 0x88, 0x89, 0x00, 0x0E, 0xDC, 0xCC, 0x6E, 0xE6, 0xDD, 0xDD, 0xD9, 0x99,
		0xBB, 0xBB, 0x67, 0x63, 0x6E, 0x0E, 0xEC, 0xCC, 0xDD, 0xDC, 0x99, 0x9F, 0xBB, 0xB9, 0x33, 0x3E
	};

	if(memcmp((const void *)logo, (const void *)0xC0000104, sizeof(logo))) {
		printf("\e[3;1HERROR");
		goto stall;
	}

	// MBC3?

	int i = 0;

	const char *const $0F = "MBC3+TIMER+BATTERY";
	const char *const $10 = "MBC3+TIMER+RAM+BATTERY";
	const char *const $11 = "MBC3";
	const char *const $12 = "MBC3+RAM";
	const char *const $13 = "MBC3+RAM+BATTERY";

	uint8_t type = *(volatile uint8_t *)0xC0000147;

	const char *MBC3;

	if((type >= 0x0f) && (type <= 0x13)) {
		const char *const LUT[] = {$0F, $10, $11, $12, $13};
		MBC3 = LUT[type - 0xf];
	} else {
		printf("\e[3;1HUNKNOWN");
		goto stall;
	}

	printf("\e[3;1H%s", MBC3);

	// ROM

	uint32_t crc;

	uint8_t ROM = *(volatile uint8_t *)0xC0000148;

	if(ROM <= 0x7) {

		volatile void *bank = (volatile void *)0xC0000000;
		crc = crc32(0, (const void *)bank, (size_t)ROM_BANK_SIZE);

		bank = (volatile void *)0xC0004000;

		for(i=1; i<(1 << (ROM+1)); i++) {
			*(volatile uint8_t *)0xC0002000 = i;
			crc = crc32(crc, (const void *)bank, (size_t)ROM_BANK_SIZE);
		}

		printf("\e[5;1HROM : % 4dKiB - %08X", 32 << ROM, crc);
	} else {
		printf("\e[5;1HROM : %02X", ROM);
	}

	// RAM

	uint8_t RAM = *(volatile uint8_t *)0xC0000149;

	if(RAM) {
		const uint8_t const LUT[] = {0, 2, 8, 32};
		printf("\e[6;1HRAM : % 4dKiB", LUT[RAM  & 3]);
	}

	// poll RTC

	if(!strstr((const char *)MBC3, (const char *)"BATTERY")) {
		goto stall;
	}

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

	int a = 0;
	int b = -1;

	*(volatile uint8_t *)0xC0000000 = 0x0a;

	volatile uint8_t *RTC = (uint8_t *)0xC000A000;

	const uint8_t const seq[] = {10, 9, 8};	// H, M, S

	int set = 0;
	int preroll = 3;

	printf("\e[9;1HY   %c H+1", 16);
	printf("\e[10;1HX   %c M+1", 16);
	printf("\e[11;1HB+A %c S=0", 16);

	i = 0;

	for(;;) {

		uint8_t snapshot[3];

		if(a > b) {

			if(preroll) preroll--;	// queue in original RTC values...

			uint32_t bitmap = poll_pad();

			if(bitmap && !preroll) {
				if(bitmap == (uint32_t)0x80) {				// H
					snapshot[0] = snapshot[0] + 1;
					if(snapshot[0] > 23) snapshot[0] = 0;
					set = 1; i = 0;
				} else if(bitmap == (uint32_t)0x40) {		// M
					snapshot[1] = snapshot[1] + 1;
					if(snapshot[1] > 59) snapshot[1] = 0;
					set = 1; i = 1;
				} else if(bitmap == (uint32_t)0x30) {		// S
					snapshot[2] = 0; set = 1; i = 2;
				}
			}

			*(volatile uint8_t *)0xC0004000 = seq[i];

			if(set) {
				*RTC = snapshot[i];
				set = 0;
			} else {
				*(volatile uint8_t *)0xC0006000 = 0;
				*(volatile uint8_t *)0xC0006000 = 1;
				snapshot[i] = *RTC;
			}

			b = a; i++; if(i == ARRAY_SIZE(seq)) {
				printf("\e[1;26H%02d:%02d:%02d\n", snapshot[0], snapshot[1], snapshot[2]);
				i = 0;
			}
		}
		a = tick;
/*
		When accessing the RTC Registers, it is recommended to wait 4 µs
		(4 M-cycles in Single Speed Mode) between any separate accesses.
*/
		asm volatile("wfi");
	}

stall:

	for(;;) asm volatile("wfi");

	return 0;
}
