# programs/Makefile
LLVM    ?= /opt/homebrew/opt/llvm/bin
CLANG   := $(LLVM)/clang
OBJDUMP := $(LLVM)/llvm-objdump

CFLAGS  := -O2 -target bpf -mcpu=v2 -Wall -Werror

SRCS := $(wildcard *.c)
OBJS := $(SRCS:.c=.o)
DIS  := $(SRCS:.c=.dis)

.PHONY: all dis clean

all: $(OBJS)

%.o: %.c
	$(CLANG) $(CFLAGS) -c $< -o $@

# disassembly for checking disassembler later
dis: $(DIS)

%.dis: %.o
	$(OBJDUMP) -d $< > $@

clean:
	rm -f *.o *.dis