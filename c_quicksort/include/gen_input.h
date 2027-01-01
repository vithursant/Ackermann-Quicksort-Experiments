#ifndef GEN_INPUT_H
#define GEN_INPUT_H

#include <stddef.h>
#include <stdint.h>

/* Values are drawn uniformly from [0, KEY_RANGE); few_unique uses [0, 10). */
#define KEY_RANGE 1000000u
#define FEW_UNIQUE_RANGE 10u

typedef enum {
    PATTERN_RANDOM,
    PATTERN_SORTED,
    PATTERN_REVERSED,
    PATTERN_FEW_UNIQUE,
    PATTERN_COUNT
} pattern;

const char *pattern_name(pattern p);

/* SplitMix64 (Steele, Lea and Flood, 2014). The Python experiments use the
 * same generator, so both languages sort exactly the same inputs. */
uint64_t splitmix64_next(uint64_t *state);

/* Fill a[0 .. n-1] with the given pattern, deterministically from seed. */
void gen_input(uint64_t *a, size_t n, pattern p, uint64_t seed);

/* qsort comparator for uint64_t. */
int cmp_u64(const void *x, const void *y);

#endif /* GEN_INPUT_H */
