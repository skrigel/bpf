// checksum.c: byte loads over ctx (Adler-32-style)
#include <stdint.h>

__attribute__((section("prog")))
uint64_t f(uint8_t *ctx) { uint32_t a = 1, b = 0;
  for (int i = 0; i < 256; i++) { a = (a + ctx[i]) % 65521; b = (b + a) % 65521; }
  return ((uint64_t)b << 16) | a; }
