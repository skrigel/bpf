CXX      ?= clang++
CXXFLAGS ?= -std=c++20 -O2 -g -Wall -Wextra -Werror -Isrc
LDFLAGS  ?=

BUILD := build

# make STATS=1: per-opcode execution counters. Separate build dir so counting
# objects never get linked into the timed binary.
STATS_BUILD := $(BUILD)/stats
ifdef STATS
CXXFLAGS += -DBPF_OPCODE_STATS
BUILD    := $(STATS_BUILD)
endif

# all .cpp under src/, except main.cpp (so tests can link the rest)
LIB_SRCS  := $(shell find src -name '*.cpp' ! -name main.cpp)
TEST_SRCS := $(shell find tests -name '*.cpp')

LIB_OBJS  := $(LIB_SRCS:%.cpp=$(BUILD)/%.o)
MAIN_OBJ  := $(BUILD)/src/main.o
TEST_OBJS := $(TEST_SRCS:%.cpp=$(BUILD)/%.o)

VM   := $(BUILD)/ebpf-vm
TEST := $(BUILD)/run-tests

.PHONY: all programs test bench profile stats debug clean

all: programs $(VM)

$(VM): $(LIB_OBJS) $(MAIN_OBJ)
	$(CXX) $^ $(LDFLAGS) -o $@

$(TEST): $(LIB_OBJS) $(TEST_OBJS)
	$(CXX) $^ $(LDFLAGS) -o $@

# compile, writing .d dependency files alongside
$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

# AArch64 LLVM only lowers a switch to a jump table at >= 13 cases; the jumptable engine has
# fewer, so lower the threshold for that one file. Drop once it handles >= 13 opcodes.
ifeq ($(shell uname -m),arm64)
$(BUILD)/src/interpreter/interpreter.o: CXXFLAGS += -mllvm -aarch64-min-jump-table-entries=4
endif

programs:
	$(MAKE) -C programs

test: programs $(TEST)
	./$(TEST)

# make bench PROG="sum ret" ENGINE=switch   (defaults: every programs/*.bin, jumptable)
PROG   ?= --all
ENGINE ?= jumptable
TRACE  ?= bench/profile.trace

bench: all
	./$(VM) bench --engine $(ENGINE) $(PROG) --out bench/results-$(ENGINE).csv

# Time Profiler run; more sets than bench so there are enough samples to read
profile: all
	@mkdir -p bench
	rm -rf $(TRACE)
	xcrun xctrace record --template 'Time Profiler' --output $(TRACE) \
		--launch -- ./$(VM) bench --engine $(ENGINE) $(PROG) --sets 1000 --out bench/profile-$(ENGINE).csv
	open $(TRACE)

# make stats PROG=sum: opcode histogram, one run per program
stats:
	$(MAKE) STATS=1 all
	./$(STATS_BUILD)/ebpf-vm stats $(PROG)

# make debug: no optimization, sanitizers on
debug: CXXFLAGS := -std=c++20 -O0 -g -Wall -Wextra -Isrc -fsanitize=address,undefined
debug: LDFLAGS  += -fsanitize=address,undefined
debug: clean all

clean:
	rm -rf $(BUILD)
	$(MAKE) -C programs clean

-include $(LIB_OBJS:.o=.d) $(MAIN_OBJ:.o=.d) $(TEST_OBJS:.o=.d)