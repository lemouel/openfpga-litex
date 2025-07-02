/*
 * Copyright (c) 2025, Noel Lemouel
 */

	.attribute arch, "rv32i2p1_m2p0_a2p1"
	.attribute unaligned_access, 0

	.text
	.global entry

entry:

	lui sp, %hi(sp)
	addi sp, sp, %lo(sp)

	// MBC3

	lui t0, 0xC0000
	li t1, 0x0a
	sb t1, 0(t0)
	lui t0, 0xC0004
	sb zero, 0(t0)

	// reloc.

	lui t0, %hi(TEXT)
	addi t0, t0, %lo(TEXT)
	lui t1, %hi(.text)
	addi t1, t1, %lo(.text)
	lui t2, %hi(_etext)
	addi t2, t2, %lo(_etext)
_0:
	beq t1, t2, _1
	lb t3, 0(t0)
	sb t3, 0(t1)
	addi t0, t0, 1
	addi t1, t1, 1
	j _0
_1:

	lui t0, %hi(DATA)
	addi t0, t0, %lo(DATA)
	lui t1, %hi(.data)
	addi t1, t1, %lo(.data)
	lui t2, %hi(_edata)
	addi t2, t2, %lo(_edata)
_2:
	beq t1, t2, _3
	lb t3, 0(t0)
	sb t3, 0(t1)
	addi t0, t0, 1
	addi t1, t1, 1
	j _2
_3:

	lui t0, %hi(.bss)
	addi t0, t0, %lo(.bss)
	lui t1, %hi(_ebss)
	addi t1, t1, %lo(_ebss)
_4:
	beq t0, t1, _5
	sb zero, 0(t0)
	addi t0, t0, 1
	j _4
_5:

	j main

	.org entry + 0x100

	.global MT

MT:

	j trap
