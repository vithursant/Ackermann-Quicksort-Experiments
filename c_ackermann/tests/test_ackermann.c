#include <inttypes.h>
#include <stdio.h>

#include "ackermann.h"

static int failures = 0;

#define CHECK_EQ(actual, expected, what, m, n)                                       \
    do {                                                                             \
        uint64_t a_ = (actual), e_ = (expected);                                     \
        if (a_ != e_) {                                                              \
            fprintf(stderr, "FAIL %s(%" PRIu64 ", %" PRIu64 "): got %" PRIu64        \
                    ", expected %" PRIu64 "\n", (what), (uint64_t)(m), (uint64_t)(n), \
                    a_, e_);                                                         \
            failures++;                                                              \
        }                                                                            \
    } while (0)

/* Reference call counter: the textbook recursion, instrumented. */
static uint64_t counted_calls;

static uint64_t ackermann_counted(uint64_t m, uint64_t n)
{
    counted_calls++;
    if (m == 0) {
        return n + 1;
    }
    if (n == 0) {
        return ackermann_counted(m - 1, 1);
    }
    return ackermann_counted(m - 1, ackermann_counted(m, n - 1));
}

int main(void)
{
    /* Known values, rows m = 0..3, columns n = 0..6. */
    static const uint64_t table[4][7] = {
        {1, 2, 3, 4, 5, 6, 7},
        {2, 3, 4, 5, 6, 7, 8},
        {3, 5, 7, 9, 11, 13, 15},
        {5, 13, 29, 61, 125, 253, 509},
    };
    for (uint64_t m = 0; m < 4; m++) {
        for (uint64_t n = 0; n < 7; n++) {
            CHECK_EQ(ackermann(m, n), table[m][n], "ackermann", m, n);
            CHECK_EQ(ackermann_iterative(m, n), table[m][n], "ackermann_iterative", m, n);
            CHECK_EQ(ackermann_closed(m, n), table[m][n], "ackermann_closed", m, n);
        }
    }

    /* Recursive, iterative and closed forms agree further out. */
    for (uint64_t n = 7; n <= 10; n++) {
        CHECK_EQ(ackermann(3, n), (UINT64_C(1) << (n + 3)) - 3, "ackermann", 3, n);
        CHECK_EQ(ackermann_iterative(3, n), ackermann_closed(3, n), "ackermann_iterative", 3, n);
    }
    CHECK_EQ(ackermann(4, 0), 13, "ackermann", 4, 0);
    CHECK_EQ(ackermann_iterative(4, 0), 13, "ackermann_iterative", 4, 0);
    CHECK_EQ(ackermann_closed(4, 1), 65533, "ackermann_closed", 4, 1);
    CHECK_EQ(ackermann_closed(3, 60), (UINT64_C(1) << 63) - 3, "ackermann_closed", 3, 60);

    /* The 64-bit range check. */
    CHECK_EQ(ackermann_fits_u64(3, 60), 1, "fits", 3, 60);
    CHECK_EQ(ackermann_fits_u64(3, 61), 0, "fits", 3, 61);
    CHECK_EQ(ackermann_fits_u64(4, 1), 1, "fits", 4, 1);
    CHECK_EQ(ackermann_fits_u64(4, 2), 0, "fits", 4, 2);
    CHECK_EQ(ackermann_fits_u64(5, 0), 1, "fits", 5, 0);
    CHECK_EQ(ackermann_fits_u64(5, 1), 0, "fits", 5, 1);
    CHECK_EQ(ackermann_closed(4, 2), 0, "ackermann_closed", 4, 2);

    /* Closed-form call counts match an instrumented recursion. */
    for (uint64_t m = 0; m <= 3; m++) {
        for (uint64_t n = 0; n <= 8; n++) {
            counted_calls = 0;
            ackermann_counted(m, n);
            CHECK_EQ(ackermann_calls(m, n), counted_calls, "ackermann_calls", m, n);
        }
    }
    counted_calls = 0;
    ackermann_counted(4, 0);
    CHECK_EQ(ackermann_calls(4, 0), counted_calls, "ackermann_calls", 4, 0);
    CHECK_EQ(ackermann_calls(3, 6), 172233, "ackermann_calls", 3, 6);
    CHECK_EQ(ackermann_calls(4, 1), UINT64_C(2862984010), "ackermann_calls", 4, 1);
    CHECK_EQ(ackermann_calls(4, 2), 0, "ackermann_calls", 4, 2);

    if (failures) {
        fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }
    printf("c_ackermann: all tests passed\n");
    return 0;
}
