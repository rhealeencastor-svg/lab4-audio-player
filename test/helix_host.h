// Host tests only. Replace Helix's CPU-specific assembly.h with C equivalents.
#ifndef _ASSEMBLY_H
#define _ASSEMBLY_H

#include <stdint.h>

typedef int64_t Word64;

static inline Word64 MADD64(Word64 sum, int x, int y) {
    return sum + (Word64)x * y;
}

static inline Word64 SAR64(Word64 x, int n) {
    return x >> n;
}

static inline int MULSHIFT32(int x, int y) {
    return (int)(((Word64)x * y) >> 32);
}

static inline int FASTABS(int x) {
    return x < 0 ? -x : x;
}

static inline int CLZ(int x) {
    return x ? __builtin_clz((unsigned)x) : 32;
}

#endif
