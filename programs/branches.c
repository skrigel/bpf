// branches.c: data-dependent branches
#include <stdint.h>

__attribute__((section("prog")))
uint64_t f(uint8_t *ctx) { uint64_t c = 0;
  for (int i = 0; i < 256; i++) c += (ctx[i] & 1) ? ctx[i] : 1;
  return c; }