/*
 * Small helpers shared by the C benchmarks: a monotonic wall clock and
 * summary statistics over repeated trials.
 */
#ifndef BENCH_H
#define BENCH_H

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdlib.h>
#include <time.h>

/* Monotonic wall-clock time in seconds (unaffected by system clock changes). */
static inline double bench_now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static int bench_cmp_double(const void *a, const void *b)
{
    double x = *(const double *)a;
    double y = *(const double *)b;
    return (x > y) - (x < y);
}

typedef struct {
    double median;
    double min;
    double mean;
} bench_stats;

/* Summarize n samples; sorts the array in place. */
static inline bench_stats bench_summarize(double *samples, size_t n)
{
    bench_stats s = {0.0, 0.0, 0.0};
    if (n == 0) {
        return s;
    }
    qsort(samples, n, sizeof samples[0], bench_cmp_double);
    double sum = 0.0;
    for (size_t i = 0; i < n; i++) {
        sum += samples[i];
    }
    s.min = samples[0];
    s.mean = sum / (double)n;
    s.median = (n % 2) ? samples[n / 2] : 0.5 * (samples[n / 2 - 1] + samples[n / 2]);
    return s;
}

#endif /* BENCH_H */
