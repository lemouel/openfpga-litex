/*
 * Copyright (c) 2025, Noel Lemouel
 */

OUTPUT_ARCH(riscv)
ENTRY(entry)

MEMORY
{
	BOOT  (rx) : ORIGIN = 0x40000000, LENGTH = 7K

	ROM   (rx) : ORIGIN = 0xc000a000, LENGTH = 7K
	RAM   (rw) : ORIGIN = 0xc000bc00, LENGTH = 1K
}

STACK_SIZE = 0x200;

SECTIONS
{
	PROVIDE (__executable_start = 0xc000a000);

	TEXT = LOADADDR(.text);

	.text :
	{
		.start = .;
		entry.o (.text)
		*(.text*)
	} > ROM AT > BOOT

	/*
		_etext first location after the last read-only loadable segment
		_edata first location after the last read-write loadable segment
	*/

	.rodata :
	{
		*(.rodata*)
		_etext = ADDR(.rodata) + SIZEOF(.rodata);
	} > ROM AT > BOOT

	DATA = LOADADDR(.data);

	.data :
	{
		*(.data*)
		*(.sdata*)
		_edata = ADDR(.data) + SIZEOF(.data);
	} > RAM AT > BOOT

	.bss :
	{
		*(.bss*)
		*(.sbss*)
		_ebss = ADDR(.bss) + SIZEOF(.bss);
	} > RAM

	.stack :
	{
		. = ALIGN(0x100);
		. += STACK_SIZE;
		sp = .;
	} > RAM

	/DISCARD/ :
	{
		*(.rela.*)
		*(.eh_frame)
		*(.riscv.attributes)
		*(.comment)
		*(.note.*)
	}
}
