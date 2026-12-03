// loop.c: backward jumps
#include <stdint.h>

__attribute__((section("prog")))
uint64_t f(void *ctx) { uint64_t s = 0; for (int i = 0; i < 1000; i++) s += i; return s; }
