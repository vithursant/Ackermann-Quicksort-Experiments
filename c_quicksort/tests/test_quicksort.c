#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gen_input.h"
#include "quicksort.h"

static int failures = 0;

typedef void (*sort_fn)(uint64_t *, size_t);

/* Sort a copy of input with fn and compare against qsort. */
static void check_sort(const char *name, sort_fn fn, const uint64_t *input, size_t n,
                       const char *what)
{
    uint64_t *got = malloc((n ? n : 1) * sizeof *got);
    uint64_t *want = malloc((n ? n : 1) * sizeof *want);
    if (got == NULL || want == NULL) {
        fprintf(stderr, "out of memory\n");
        exit(1);
    }
    if (n) {
        memcpy(got, input, n * sizeof *got);
        memcpy(want, input, n * sizeof *want);
    }
    qsort(want, n, sizeof want[0], cmp_u64);
    fn(got, n);
    if (n && memcmp(got, want, n * sizeof *got) != 0) {
        fprintf(stderr, "FAIL %s on %s input, n = %zu\n", name, what, n);
        failures++;
    }
    free(got);
    free(want);
}

static void check_all_inputs(const char *name, sort_fn fn, size_t n)
{
    uint64_t *a = malloc((n ? n : 1) * sizeof *a);
    if (a == NULL) {
        fprintf(stderr, "out of memory\n");
        exit(1);
    }
    for (int p = 0; p < PATTERN_COUNT; p++) {
        for (uint64_t seed = 0; seed < 3; seed++) {
            gen_input(a, n, (pattern)p, seed);
            check_sort(name, fn, a, n, pattern_name((pattern)p));
        }
    }
    for (size_t i = 0; i < n; i++) {
        a[i] = 42;
    }
    check_sort(name, fn, a, n, "all_equal");
    for (size_t i = 0; i < n; i++) {
        a[i] = i < n / 2 ? i : n - i;   /* organ pipe */
    }
    check_sort(name, fn, a, n, "organ_pipe");
    for (size_t i = 0; i < n; i++) {
        a[i] = i % 2 ? UINT64_MAX : 0;  /* extreme keys, alternating */
    }
    check_sort(name, fn, a, n, "alternating_extremes");
    free(a);
}

int main(void)
{
    /* Reference output of SplitMix64 from state 0; the Python generator is
     * checked against the same values, so both languages sort equal inputs. */
    uint64_t state = 0;
    static const uint64_t ref[3] = {
        UINT64_C(0xE220A8397B1DCDAF), UINT64_C(0x6E789E6AA1B965F4),
        UINT64_C(0x06C45D188009454F),
    };
    for (int i = 0; i < 3; i++) {
        uint64_t got = splitmix64_next(&state);
        if (got != ref[i]) {
            fprintf(stderr, "FAIL splitmix64 output %d: %016" PRIx64 "\n", i, got);
            failures++;
        }
    }
    uint64_t first[1];
    gen_input(first, 1, PATTERN_RANDOM, 1);
    if (first[0] != UINT64_C(0x910A2DEC89025CC1) % KEY_RANGE) {
        fprintf(stderr, "FAIL gen_input seed 1 first value: %" PRIu64 "\n", first[0]);
        failures++;
    }

    static const size_t small[] = {0, 1, 2, 3, 4, 5, 7, 8, 16, 31, 100, 1000};
    for (size_t i = 0; i < sizeof small / sizeof small[0]; i++) {
        check_all_inputs("quicksort_classic", quicksort_classic, small[i]);
        check_all_inputs("quicksort", quicksort, small[i]);
    }
    /* Large adversarial inputs: would be quadratic and about 200000 frames
     * deep for the classic variant, so only the hardened one runs here. */
    check_all_inputs("quicksort", quicksort, 200000);

    if (failures) {
        fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }
    printf("c_quicksort: all tests passed\n");
    return 0;
}
