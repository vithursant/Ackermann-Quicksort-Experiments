#ifndef ACKERMANN_H
#define ACKERMANN_H

#include <stdint.h>

/*
 * Ackermann-Peter function:
 *   A(0, n) = n + 1
 *   A(m, 0) = A(m - 1, 1)                 for m > 0
 *   A(m, n) = A(m - 1, A(m, n - 1))       for m > 0, n > 0
 */

/* Plain recursive definition (the subject of the experiments). */
uint64_t ackermann(uint64_t m, uint64_t n);

/* Same function with an explicit heap-allocated stack instead of the call
 * stack. Returns 0 (never a valid value of A) if memory runs out. */
uint64_t ackermann_iterative(uint64_t m, uint64_t n);

/* Nonzero when A(m, n) fits in a uint64_t. Evaluating A(m, n) outside this
 * range would silently wrap around, so the drivers refuse to do it. */
int ackermann_fits_u64(uint64_t m, uint64_t n);

/* Closed forms, valid whenever ackermann_fits_u64(m, n):
 *   A(1, n) = n + 2, A(2, n) = 2n + 3, A(3, n) = 2^(n+3) - 3,
 *   A(4, 0) = 13, A(4, 1) = A(5, 0) = 65533. Returns 0 outside that range. */
uint64_t ackermann_closed(uint64_t m, uint64_t n);

/* Number of invocations of ackermann() (including the outer call) needed to
 * evaluate A(m, n) recursively. Returns 0 if the count does not fit in a
 * uint64_t or A(m, n) itself does not fit. */
uint64_t ackermann_calls(uint64_t m, uint64_t n);

#endif /* ACKERMANN_H */
