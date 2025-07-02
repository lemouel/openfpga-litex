
TOPDIR := $(shell pwd)
export TOPDIR

include $(TOPDIR)/rules.mk

all: MBC3.elf MBC3.bin

CFLAGS += -march=rv32imazicsr -mabi=ilp32 -fno-builtin -ffreestanding -nostdinc -O2 -I$(GCCINC) -I. -DVT

OBJS = entry.o \
		strstr.o \
		string.o \
		video.o \
		ansi.o \
		terminal.o \
		vsprintf.o \
		crc32.o \
		main.o

DEP = $(OBJS:%.o=%.d)

%.o:	%.S
	$(CC) $(CFLAGS) -MMD -c -o $@ $<

%.o:	%.c
	$(CC) $(CFLAGS) -MMD -c -o $@ $<

%.elf: %.lds $(OBJS)
	$(eval TEXT_BASE := $(shell cat $< | grep __executable_start | sed -e '/^[^(]*(\([^)]*\)).*/s//\1/' | cut -d= -f2 | sed -e 's/^[ \t]*//;s/[ \t]*$$//'))
	$(eval LDFLAGS = -m elf32lriscv -Bstatic -gc-sections -T $< -Ttext $(TEXT_BASE))
	$(LD) $(LDFLAGS) $(OBJS) -Map $*.map -o $@ $(GCCLIB)

%.bin: %.elf
	$(OBJCOPY) -O binary --gap-fill=0xff $< $@

.SECONDARY: $(OBJS)

-include $(DEP)

clean:
	find . -type f \
		-name "*.o" -exec rm -vf {} \; \
		-o -name "*.elf" -exec rm -vf {} \; \
		-o -name "*.bin" -exec rm -vf {} \; \
		-o -name "*.map" -exec rm -vf {} \;

mrclean: clean
	find . -type f -name "*.d" -exec rm -vf {} \;

.PHONY: force
