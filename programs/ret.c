// ret.c: constant return
#include <stdint.h>

__attribute__((section("prog")))
uint64_t f(void *ctx) { return 42; }
