#ifndef QUICKSORT_H
#define QUICKSORT_H

#include <stddef.h>
#include <stdint.h>

/*
 * Both functions sort a[0 .. n-1] in ascending order, in place.
 */

/* Textbook recursive quicksort: Lomuto partition with the last element as
 * the pivot (Algorithms 1 and 2 in the README). Quadratic time and linear
 * recursion depth on sorted, reversed or duplicate-heavy input. */
void quicksort_classic(uint64_t *a, size_t n);

/* Recursive quicksort hardened against those inputs: median-of-three pivot,
 * Hoare partition (balanced splits on runs of equal keys), and recursion on
 * the smaller side only, so the stack depth is at most about log2(n). */
void quicksort(uint64_t *a, size_t n);

#endif /* QUICKSORT_H */
