#include <stdlib.h>

#include "gen_input.h"

const char *pattern_name(pattern p)
{
    static const char *const names[PATTERN_COUNT] = {
        "random", "sorted", "reversed", "few_unique",
    };
    return ((unsigned)p < PATTERN_COUNT) ? names[p] : "unknown";
}

uint64_t splitmix64_next(uint64_t *state)
{
    uint64_t z = (*state += UINT64_C(0x9E3779B97F4A7C15));
    z = (z ^ (z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94D049BB133111EB);
    return z ^ (z >> 31);
}

int cmp_u64(const void *x, const void *y)
{
    uint64_t a = *(const uint64_t *)x;
    uint64_t b = *(const uint64_t *)y;
    return (a > b) - (a < b);
}

void gen_input(uint64_t *a, size_t n, pattern p, uint64_t seed)
{
    uint64_t state = seed;
    uint64_t range = (p == PATTERN_FEW_UNIQUE) ? FEW_UNIQUE_RANGE : KEY_RANGE;

    for (size_t i = 0; i < n; i++) {
        a[i] = splitmix64_next(&state) % range;
    }
    if (p == PATTERN_SORTED || p == PATTERN_REVERSED) {
        qsort(a, n, sizeof a[0], cmp_u64);
    }
    if (p == PATTERN_REVERSED) {
        for (size_t i = 0, j = n; i + 1 < j; i++, j--) {
            uint64_t t = a[i];
            a[i] = a[j - 1];
            a[j - 1] = t;
        }
    }
}
