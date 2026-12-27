// programs/sum.c
#include <stdint.h>

__attribute__((section("prog")))
uint64_t sum(uint8_t *ctx) {
    uint64_t total = 0;
    for (int i = 0; i < 1000; i++)  
        total += ctx[i];
    return total;
}