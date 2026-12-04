CXX      ?= clang++
CXXFLAGS ?= -std=c++20 -O2 -g -Wall -Wextra -Werror -Isrc
LDFLAGS  ?=

BUILD := build

# all .cpp under src/, except main.cpp (so tests can link the rest)
LIB_SRCS  := $(shell find src -name '*.cpp' ! -name main.cpp)
TEST_SRCS := $(shell find tests -name '*.cpp')

LIB_OBJS  := $(LIB_SRCS:%.cpp=$(BUILD)/%.o)
MAIN_OBJ  := $(BUILD)/src/main.o
TEST_OBJS := $(TEST_SRCS:%.cpp=$(BUILD)/%.o)

# TODO: make this point to something
VM   := $(BUILD)/ebpf-vm
TEST := $(BUILD)/run-tests

.PHONY: all programs test bench debug clean

all: programs $(VM)

$(VM): $(LIB_OBJS) $(MAIN_OBJ)
	$(CXX) $^ $(LDFLAGS) -o $@

$(TEST): $(LIB_OBJS) $(TEST_OBJS)
	$(CXX) $^ $(LDFLAGS) -o $@

# compile, writing .d dependency files alongside
$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

programs:
	$(MAKE) -C programs

test: programs $(TEST)
	./$(TEST)

bench: all
	./$(VM) bench --all --out bench/results.csv

# make debug: no optimization, sanitizers on
debug: CXXFLAGS := -std=c++20 -O0 -g -Wall -Wextra -Isrc -fsanitize=address,undefined
debug: LDFLAGS  += -fsanitize=address,undefined
debug: clean all

clean:
	rm -rf $(BUILD)
	$(MAKE) -C programs clean

-include $(LIB_OBJS:.o=.d) $(MAIN_OBJ:.o=.d) $(TEST_OBJS:.o=.d)