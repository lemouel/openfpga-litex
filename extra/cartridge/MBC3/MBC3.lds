/*
 * Copyright (c) 2025, Noel Lemouel
 */

OUTPUT_ARCH(riscv)
ENTRY(entry)

MEMORY
{
	ROM   (rx) : ORIGIN = 0x40000000, LENGTH = 32K
	RAM   (rx) : ORIGIN = 0x40008000, LENGTH = 8K
}

STACK_SIZE = 0x400;

SECTIONS
{
	PROVIDE (__executable_start = 0x40000000);

	.text :
	{
		.start = .;
		entry.o (.text)
		*(.text*)
	} > ROM

	/*
		_etext first location after the last read-only loadable segment
		_edata first location after the last read-write loadable segment
	*/

	.rodata :
	{
		*(.rodata*)
		_etext = ADDR(.rodata) + SIZEOF(.rodata);
	} > ROM

	.data :
	{
		*(.data*)
		*(.sdata*)
		_edata = ADDR(.data) + SIZEOF(.data);
	} > RAM AT > ROM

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
