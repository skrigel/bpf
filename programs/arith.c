// arith.c: ALU, 32- vs 64-bit, signed ops
#include <stdint.h>

__attribute__((section("prog")))
uint64_t f(uint64_t *ctx) { return (ctx[0] * 3 + ctx[1]) ^ (ctx[0] >> 2); }
