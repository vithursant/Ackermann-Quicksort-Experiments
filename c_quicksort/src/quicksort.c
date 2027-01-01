#include <stddef.h>

#include "quicksort.h"

/* Signed indices keep "left - 1" and "right + 1" well defined at the array
 * ends, which unsigned indices do not. */
typedef ptrdiff_t idx;

static inline void swap(uint64_t *a, uint64_t *b)
{
    uint64_t t = *a;
    *a = *b;
    *b = t;
}

/* ---- Classic: Algorithms 1 and 2 ---------------------------------------- */

static idx partition_lomuto(uint64_t *data, idx left, idx right)
{
    uint64_t pivot = data[right];
    idx i = left - 1;
    for (idx j = left; j < right; j++) {
        if (data[j] < pivot) {
            i++;
            swap(&data[i], &data[j]);
        }
    }
    swap(&data[i + 1], &data[right]);
    return i + 1;
}

static void quicksort_classic_range(uint64_t *data, idx left, idx right)
{
    if (left < right) {
        idx p = partition_lomuto(data, left, right);
        quicksort_classic_range(data, left, p - 1);
        quicksort_classic_range(data, p + 1, right);
    }
}

void quicksort_classic(uint64_t *a, size_t n)
{
    if (n > 1) {
        quicksort_classic_range(a, 0, (idx)n - 1);
    }
}

/* ---- Hardened: median-of-three, Hoare partition, smaller side first ------ */

/* Returns p with lo <= p < hi such that every element of a[lo..p] is <= every
 * element of a[p+1..hi]. Both parts are nonempty, so recursion always shrinks. */
static idx partition_hoare_m3(uint64_t *a, idx lo, idx hi)
{
    idx mid = lo + (hi - lo) / 2;

    /* Order a[lo] <= a[mid] <= a[hi]; the median then sits at mid. */
    if (a[mid] < a[lo]) {
        swap(&a[mid], &a[lo]);
    }
    if (a[hi] < a[lo]) {
        swap(&a[hi], &a[lo]);
    }
    if (a[hi] < a[mid]) {
        swap(&a[hi], &a[mid]);
    }
    uint64_t pivot = a[mid];

    idx i = lo - 1;
    idx j = hi + 1;
    for (;;) {
        do {
            i++;
        } while (a[i] < pivot);
        do {
            j--;
        } while (a[j] > pivot);
        if (i >= j) {
            return j;
        }
        swap(&a[i], &a[j]);
    }
}

static void quicksort_range(uint64_t *a, idx lo, idx hi)
{
    while (lo < hi) {
        idx p = partition_hoare_m3(a, lo, hi);
        /* Recurse into the smaller part, loop on the larger one. */
        if (p - lo < hi - p) {
            quicksort_range(a, lo, p);
            lo = p + 1;
        } else {
            quicksort_range(a, p + 1, hi);
            hi = p;
        }
    }
}

void quicksort(uint64_t *a, size_t n)
{
    if (n > 1) {
        quicksort_range(a, 0, (idx)n - 1);
    }
}
