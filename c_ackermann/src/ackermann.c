#include <stdlib.h>

#include "ackermann.h"

uint64_t ackermann(uint64_t m, uint64_t n)
{
    if (m == 0) {
        return n + 1;
    }
    if (n == 0) {
        return ackermann(m - 1, 1);
    }
    return ackermann(m - 1, ackermann(m, n - 1));
}

uint64_t ackermann_iterative(uint64_t m, uint64_t n)
{
    /* Stack of pending outer arguments m. Each step pops one m and applies
     * one rule of the definition to the running value n. */
    size_t cap = 64;
    size_t top = 0;
    uint64_t *stack = malloc(cap * sizeof *stack);
    if (stack == NULL) {
        return 0;
    }
    stack[top++] = m;

    while (top > 0) {
        if (top + 2 > cap) {
            size_t new_cap = cap * 2;
            uint64_t *grown = realloc(stack, new_cap * sizeof *stack);
            if (grown == NULL) {
                free(stack);
                return 0;
            }
            stack = grown;
            cap = new_cap;
        }
        uint64_t mm = stack[--top];
        if (mm == 0) {
            n = n + 1;
        } else if (n == 0) {
            stack[top++] = mm - 1;
            n = 1;
        } else {
            stack[top++] = mm - 1;
            stack[top++] = mm;
            n = n - 1;
        }
    }

    free(stack);
    return n;
}

int ackermann_fits_u64(uint64_t m, uint64_t n)
{
    switch (m) {
    case 0: return n <= UINT64_MAX - 1;
    case 1: return n <= UINT64_MAX - 2;
    case 2: return n <= (UINT64_MAX - 3) / 2;
    case 3: return n <= 60;           /* 2^63 - 3 fits, 2^64 - 3 does not */
    case 4: return n <= 1;            /* A(4, 2) = 2^65536 - 3 */
    case 5: return n == 0;            /* A(5, 0) = A(4, 1) */
    default: return 0;                /* A(6, 0) = A(5, 1) = A(4, 65533) */
    }
}

uint64_t ackermann_closed(uint64_t m, uint64_t n)
{
    if (!ackermann_fits_u64(m, n)) {
        return 0;
    }
    switch (m) {
    case 0: return n + 1;
    case 1: return n + 2;
    case 2: return 2 * n + 3;
    case 3: return (UINT64_C(1) << (n + 3)) - 3;
    case 4: return n == 0 ? 13 : 65533;
    default: return 65533;            /* A(5, 0) */
    }
}

/* a + b, or 0 when either is 0 (overflow marker) or the sum overflows. */
static uint64_t add_checked(uint64_t a, uint64_t b)
{
    uint64_t r;
    if (a == 0 || b == 0 || __builtin_add_overflow(a, b, &r)) {
        return 0;
    }
    return r;
}

uint64_t ackermann_calls(uint64_t m, uint64_t n)
{
    if (!ackermann_fits_u64(m, n)) {
        return 0;
    }
    if (m == 0) {
        return 1;
    }
    if (m == 1 || m == 2) {
        /* C(1, n) = 2n + 2 and C(2, n) = 2n^2 + 7n + 5, from the recurrence
         * below with the closed forms for A(0, .) and A(1, .). */
        uint64_t a, b, r;
        uint64_t k = (m == 1) ? 2 : 7;
        if (__builtin_mul_overflow(n, k, &a)) {
            return 0;
        }
        if (m == 1) {
            return __builtin_add_overflow(a, 2, &r) ? 0 : r;
        }
        if (__builtin_mul_overflow(n, n, &b) || __builtin_mul_overflow(b, 2, &b) ||
            __builtin_add_overflow(a, b, &r) || __builtin_add_overflow(r, 5, &r)) {
            return 0;
        }
        return r;
    }
    if (n == 0) {
        return add_checked(1, ackermann_calls(m - 1, 1));
    }
    /* One call for A(m, n) itself, the calls for the inner A(m, n - 1) and
     * the calls for the outer A(m - 1, A(m, n - 1)). */
    uint64_t inner = ackermann_calls(m, n - 1);
    uint64_t outer = ackermann_calls(m - 1, ackermann_closed(m, n - 1));
    return add_checked(1, add_checked(inner, outer));
}
