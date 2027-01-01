/*
 * Quicksort benchmark driver.
 *
 *   quicksort [-t TRIALS] [-n MAX_N] [-s SEED] [-o results.csv]
 *
 * For every variant, input pattern and size, each trial sorts freshly
 * generated inputs (seeded, identical to the Python driver) and times only
 * the sorting. Fast sorts are repeated on independent inputs until a trial
 * lasts at least MIN_TRIAL_SECONDS (or holds MAX_TRIAL_ELEMENTS keys).
 * Every result is checked against qsort outside the timed region.
 */
#include "bench.h"

#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "gen_input.h"
#include "quicksort.h"

#define MIN_TRIAL_SECONDS 0.02
#define SLOW_SORT_SECONDS 1.0
#define MAX_TRIAL_ELEMENTS 200000   /* cap on reps * n, to bound memory */
/* The classic variant is quadratic (and recurses n deep) on non-random
 * input, so it only runs on those patterns up to this size. */
#define CLASSIC_ADVERSARIAL_MAX_N 10000

typedef void (*sort_fn)(uint64_t *, size_t);

static void stdlib_qsort(uint64_t *a, size_t n)
{
    qsort(a, n, sizeof a[0], cmp_u64);
}

typedef struct {
    const char *name;
    sort_fn fn;
} variant;

static const variant VARIANTS[] = {
    {"classic", quicksort_classic},
    {"hardened", quicksort},
    {"stdlib", stdlib_qsort},
};

static const size_t SIZES[] = {100, 1000, 10000, 100000, 1000000};

static void usage(const char *prog)
{
    fprintf(stderr, "usage: %s [-t trials] [-n max_n] [-s seed] [-o results.csv]\n", prog);
}

static void *xmalloc(size_t bytes)
{
    void *p = malloc(bytes ? bytes : 1);
    if (p == NULL) {
        fprintf(stderr, "out of memory (%zu bytes)\n", bytes);
        exit(1);
    }
    return p;
}

/* Seed of repetition r in trial k (k = 0 is the warmup). The Python driver
 * uses the same formula. REPS_STRIDE > MAX_TRIAL_ELEMENTS keeps all seeds
 * distinct. */
#define REPS_STRIDE 1000003u

static uint64_t input_seed(uint64_t base, unsigned k, size_t r)
{
    return base + (uint64_t)k * REPS_STRIDE + (uint64_t)r;
}

/* Sort `reps` independently generated inputs with v, verify each against
 * qsort and return the seconds per sort. Every repetition gets its own
 * input: re-sorting one array lets the branch predictor learn it, which
 * made small sizes look up to 3x faster in a first version of this code. */
static double run_trial(const variant *v, pattern p, size_t n, uint64_t base_seed,
                        unsigned k, size_t reps)
{
    uint64_t *inputs = xmalloc(reps * n * sizeof *inputs);
    uint64_t *expected = xmalloc(reps * n * sizeof *expected);

    for (size_t r = 0; r < reps; r++) {
        gen_input(inputs + r * n, n, p, input_seed(base_seed, k, r));
    }
    memcpy(expected, inputs, reps * n * sizeof *inputs);
    for (size_t r = 0; r < reps; r++) {
        qsort(expected + r * n, n, sizeof expected[0], cmp_u64);
    }

    double start = bench_now();
    for (size_t r = 0; r < reps; r++) {
        v->fn(inputs + r * n, n);
    }
    double elapsed = bench_now() - start;

    if (memcmp(inputs, expected, reps * n * sizeof *expected) != 0) {
        fprintf(stderr, "error: %s produced a wrong result on %s input, n = %zu\n",
                v->name, pattern_name(p), n);
        exit(1);
    }

    free(expected);
    free(inputs);
    return elapsed / (double)reps;
}

int main(int argc, char *argv[])
{
    int trials = 7;
    size_t max_n = 1000000;
    uint64_t seed = 1;
    const char *csv_path = NULL;
    int opt;

    while ((opt = getopt(argc, argv, "t:n:s:o:h")) != -1) {
        switch (opt) {
        case 't':
            trials = atoi(optarg);
            break;
        case 'n':
            max_n = (size_t)strtoull(optarg, NULL, 10);
            break;
        case 's':
            seed = strtoull(optarg, NULL, 10);
            break;
        case 'o':
            csv_path = optarg;
            break;
        default:
            usage(argv[0]);
            return opt == 'h' ? 0 : 2;
        }
    }
    if (trials < 1 || optind != argc) {
        usage(argv[0]);
        return 2;
    }

    FILE *csv = NULL;
    if (csv_path != NULL) {
        csv = fopen(csv_path, "w");
        if (csv == NULL) {
            perror(csv_path);
            return 1;
        }
        fprintf(csv, "language,variant,pattern,n,reps,trials,median_s,min_s,mean_s,"
                     "ns_per_nlog2n\n");
    }

    double *samples = xmalloc((size_t)trials * sizeof *samples);
    for (size_t vi = 0; vi < sizeof VARIANTS / sizeof VARIANTS[0]; vi++) {
        const variant *v = &VARIANTS[vi];
        for (int pi = 0; pi < PATTERN_COUNT; pi++) {
            pattern p = (pattern)pi;
            for (size_t si = 0; si < sizeof SIZES / sizeof SIZES[0]; si++) {
                size_t n = SIZES[si];
                if (n > max_n) {
                    continue;
                }
                if (v->fn == quicksort_classic && p != PATTERN_RANDOM &&
                    n > CLASSIC_ADVERSARIAL_MAX_N) {
                    continue;
                }

                /* Warmup run on its own seed; it also sizes the trials. */
                double first = run_trial(v, p, n, seed, 0, 1);
                size_t reps = 1;
                if (first < MIN_TRIAL_SECONDS) {
                    double per = first > 1e-9 ? first : 1e-9;
                    size_t max_reps = n < MAX_TRIAL_ELEMENTS ? MAX_TRIAL_ELEMENTS / n : 1;
                    reps = (size_t)ceil(MIN_TRIAL_SECONDS / per);
                    if (reps > max_reps) {
                        reps = max_reps;
                    }
                }
                int t_count = (first > SLOW_SORT_SECONDS && trials > 3) ? 3 : trials;

                for (int t = 0; t < t_count; t++) {
                    samples[t] = run_trial(v, p, n, seed, (unsigned)t + 1, reps);
                }
                bench_stats s = bench_summarize(samples, (size_t)t_count);
                double nlogn = (double)n * log2((double)n);
                double ns_per = s.median * 1e9 / nlogn;

                printf("%-8s %-10s n=%-8zu median %.6e s  min %.6e s  "
                       "(%d trials x %zu reps)  %.3f ns per n*log2(n)\n",
                       v->name, pattern_name(p), n, s.median, s.min, t_count, reps, ns_per);
                fflush(stdout);
                if (csv != NULL) {
                    fprintf(csv, "c,%s,%s,%zu,%zu,%d,%.9e,%.9e,%.9e,%.4f\n",
                            v->name, pattern_name(p), n, reps, t_count,
                            s.median, s.min, s.mean, ns_per);
                    fflush(csv);
                }
            }
        }
    }
    free(samples);

    if (csv != NULL) {
        fclose(csv);
    }
    return 0;
}
