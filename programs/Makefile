# programs/Makefile
LLVM    ?= /opt/homebrew/opt/llvm/bin
CLANG   := $(LLVM)/clang
OBJDUMP := $(LLVM)/llvm-objdump
OBJCOPY := $(LLVM)/llvm-objcopy

CFLAGS  := -O2 -target bpf -mcpu=v2 -Wall -Werror

SRCS := $(wildcard *.c)
OBJS := $(SRCS:.c=.o)
BINS := $(SRCS:.c=.bin)
DIS  := $(SRCS:.c=.dis)

.PHONY: all dis clean

all: $(OBJS) $(BINS)

%.o: %.c
	$(CLANG) $(CFLAGS) -c $< -o $@

# loader expects raw instructions, so strip ELF down to the "prog" section
%.bin: %.o
	$(OBJCOPY) -O binary --only-section=prog $< $@

# disassembly for checking disassembler later
dis: $(DIS)

%.dis: %.o
	$(OBJDUMP) -d $< > $@

clean:
	rm -f *.o *.bin *.dis