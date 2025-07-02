
# CROSS_COMPILE ?= riscv32-openfpga-linux-uclibc-
CROSS_COMPILE ?= riscv64-unknown-elf-

GCCINC := $(shell $(CROSS_COMPILE)gcc -print-file-name=include)
GCCLIB := $(shell $(CROSS_COMPILE)gcc -print-file-name=libgcc.a)

AS	= $(CROSS_COMPILE)as
LD	= $(CROSS_COMPILE)ld
CC	= $(CROSS_COMPILE)gcc
CPP = $(CC) -E
AR	= $(CROSS_COMPILE)ar
NM	= $(CROSS_COMPILE)nm
STRIP	= $(CROSS_COMPILE)strip
OBJCOPY = $(CROSS_COMPILE)objcopy
OBJDUMP = $(CROSS_COMPILE)objdump
RANLIB = $(CROSS_COMPILE)ranlib
