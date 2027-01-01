/*
 * Ackermann benchmark driver.
 *
 *   ackermann M N                 evaluate A(M, N) once and report the time
 *   ackermann [-t TRIALS] [-o results.csv] [-f]
 *                                 run the benchmark grid (-f adds A(4, 1))
 */
#include "bench.h"

#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "ackermann.h"

#define MIN_TRIAL_SECONDS 0.02     /* repeat fast calls until a trial lasts this long */
#define SLOW_CALL_SECONDS 1.0      /* calls slower than this get at most 3 trials */
#define MAX_REPS 10000000ULL

typedef uint64_t (*ack_fn)(uint64_t, uint64_t);

typedef struct {
    const char *name;
    ack_fn fn;
} variant;

static const variant VARIANTS[] = {
    {"recursive", ackermann},
    {"iterative", ackermann_iterative},
};

typedef struct {
    uint64_t m, n;
} pair;

static const pair DEFAULT_PAIRS[] = {
    {0, 6}, {1, 6}, {2, 6}, {4, 0},
    {3, 1}, {3, 2}, {3, 3}, {3, 4}, {3, 5}, {3, 6}, {3, 7}, {3, 8}, {3, 9}, {3, 10},
};

static const pair FULL_PAIRS[] = {
    {4, 1},
};

static volatile uint64_t sink;

static int parse_u64(const char *s, uint64_t *out)
{
    char *end = NULL;
    if (s == NULL || *s == '\0' || *s == '-') {
        return 0;
    }
    unsigned long long v = strtoull(s, &end, 10);
    if (*end != '\0') {
        return 0;
    }
    *out = (uint64_t)v;
    return 1;
}

static void usage(const char *prog)
{
    fprintf(stderr,
            "usage: %s M N\n"
            "       %s [-t trials] [-o results.csv] [-f]\n", prog, prog);
}

static int bench_one(FILE *csv, const variant *v, pair p, int trials)
{
    volatile uint64_t vm = p.m, vn = p.n;
    uint64_t expected = ackermann_closed(p.m, p.n);
    uint64_t calls = ackermann_calls(p.m, p.n);

    /* Warmup run, which also calibrates how many calls one trial needs. */
    double t0 = bench_now();
    uint64_t result = v->fn(vm, vn);
    double first = bench_now() - t0;

    if (result != expected) {
        fprintf(stderr, "error: %s A(%" PRIu64 ", %" PRIu64 ") = %" PRIu64
                ", expected %" PRIu64 "\n", v->name, p.m, p.n, result, expected);
        return 0;
    }

    uint64_t reps = 1;
    if (first < MIN_TRIAL_SECONDS) {
        double per = first > 1e-9 ? first : 1e-9;
        reps = (uint64_t)ceil(MIN_TRIAL_SECONDS / per);
        if (reps > MAX_REPS) {
            reps = MAX_REPS;
        }
    }
    if (first > SLOW_CALL_SECONDS && trials > 3) {
        trials = 3;
    }

    double *samples = malloc((size_t)trials * sizeof *samples);
    if (samples == NULL) {
        return 0;
    }
    for (int t = 0; t < trials; t++) {
        double start = bench_now();
        for (uint64_t r = 0; r < reps; r++) {
            sink += v->fn(vm, vn);
        }
        samples[t] = (bench_now() - start) / (double)reps;
    }
    bench_stats s = bench_summarize(samples, (size_t)trials);
    free(samples);

    double ns_per_call = calls ? s.median * 1e9 / (double)calls : 0.0;
    printf("%-9s A(%" PRIu64 ",%2" PRIu64 ") = %-10" PRIu64 " calls %-12" PRIu64
           " median %.6e s  min %.6e s  (%d trials x %" PRIu64 " reps)  %.2f ns/call\n",
           v->name, p.m, p.n, result, calls, s.median, s.min, trials, reps, ns_per_call);
    fflush(stdout);
    if (csv != NULL) {
        fprintf(csv, "c,%s,%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64
                ",%d,%.9e,%.9e,%.9e,%.4f\n",
                v->name, p.m, p.n, result, calls, reps, trials,
                s.median, s.min, s.mean, ns_per_call);
        fflush(csv);
    }
    return 1;
}

int main(int argc, char *argv[])
{
    int trials = 7;
    int full = 0;
    const char *csv_path = NULL;
    int opt;

    while ((opt = getopt(argc, argv, "t:o:fh")) != -1) {
        switch (opt) {
        case 't':
            trials = atoi(optarg);
            if (trials < 1) {
                usage(argv[0]);
                return 2;
            }
            break;
        case 'o':
            csv_path = optarg;
            break;
        case 'f':
            full = 1;
            break;
        default:
            usage(argv[0]);
            return opt == 'h' ? 0 : 2;
        }
    }

    if (argc - optind == 2) {
        uint64_t m, n;
        if (!parse_u64(argv[optind], &m) || !parse_u64(argv[optind + 1], &n)) {
            usage(argv[0]);
            return 2;
        }
        if (!ackermann_fits_u64(m, n)) {
            fprintf(stderr, "A(%" PRIu64 ", %" PRIu64 ") does not fit in 64 bits\n", m, n);
            return 1;
        }
        double t0 = bench_now();
        uint64_t a = ackermann(m, n);
        double elapsed = bench_now() - t0;
        printf("A(%" PRIu64 ", %" PRIu64 ") = %" PRIu64 "  (%" PRIu64 " calls, %.6f s)\n",
               m, n, a, ackermann_calls(m, n), elapsed);
        return 0;
    }
    if (argc != optind) {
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
        fprintf(csv, "language,variant,m,n,result,calls,reps,trials,"
                     "median_s,min_s,mean_s,ns_per_call\n");
    }

    int ok = 1;
    for (size_t v = 0; v < sizeof VARIANTS / sizeof VARIANTS[0]; v++) {
        for (size_t i = 0; i < sizeof DEFAULT_PAIRS / sizeof DEFAULT_PAIRS[0]; i++) {
            ok &= bench_one(csv, &VARIANTS[v], DEFAULT_PAIRS[i], trials);
        }
        if (full) {
            for (size_t i = 0; i < sizeof FULL_PAIRS / sizeof FULL_PAIRS[0]; i++) {
                ok &= bench_one(csv, &VARIANTS[v], FULL_PAIRS[i], trials);
            }
        }
    }

    if (csv != NULL) {
        fclose(csv);
    }
    return ok ? 0 : 1;
}
