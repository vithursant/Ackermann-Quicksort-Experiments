#!/usr/bin/env python3
"""Ackermann experiments (Python).

    python3 ackermann.py M N                  evaluate A(M, N) once
    python3 ackermann.py [--trials T] [--csv results.csv] [--full]
                                              run the benchmark grid

The grid, the trial rules and the CSV columns match the C driver in
c_ackermann/, so the two languages can be compared row by row.
"""

import argparse
import gc
import math
import statistics
import sys
import time

MIN_TRIAL_SECONDS = 0.02  # repeat fast calls until a trial lasts this long
SLOW_CALL_SECONDS = 1.0   # calls slower than this get at most 3 trials
MAX_REPS = 10_000_000

DEFAULT_PAIRS = [(0, 6), (1, 6), (2, 6), (4, 0)] + [(3, n) for n in range(1, 11)]
# A(4, 1) makes 2,862,984,010 calls: seconds in C, about two minutes per call here.
FULL_PAIRS = [(4, 1)]


def ackermann(m, n):
    """Ackermann-Peter function, straight from the recursive definition."""
    if m == 0:
        return n + 1
    if n == 0:
        return ackermann(m - 1, 1)
    return ackermann(m - 1, ackermann(m, n - 1))


def ackermann_iterative(m, n):
    """Same function with an explicit stack, so no recursion limit applies."""
    stack = [m]
    while stack:
        m = stack.pop()
        if m == 0:
            n += 1
        elif n == 0:
            stack.append(m - 1)
            n = 1
        else:
            stack.append(m - 1)
            stack.append(m)
            n -= 1
    return n


def ackermann_closed(m, n):
    """Closed forms for m <= 3 (and A(4, 0), A(4, 1)); None elsewhere."""
    if m == 0:
        return n + 1
    if m == 1:
        return n + 2
    if m == 2:
        return 2 * n + 3
    if m == 3:
        return 2 ** (n + 3) - 3
    if m == 4 and n <= 1:
        return 13 if n == 0 else 65533
    return None


def ackermann_calls(m, n):
    """Number of invocations of ackermann() needed to evaluate A(m, n).

    Uses C(1, n) = 2n + 2, C(2, n) = 2n^2 + 7n + 5 and, for m >= 3,
    C(m, 0) = 1 + C(m - 1, 1), C(m, n) = 1 + C(m, n - 1) + C(m - 1, A(m, n - 1)).
    Returns None when A(m, n - 1) has no closed form here.
    """
    if m == 0:
        return 1
    if m == 1:
        return 2 * n + 2
    if m == 2:
        return 2 * n * n + 7 * n + 5
    total = 1 + ackermann_calls(m - 1, 1)  # C(m, 0)
    for k in range(1, n + 1):
        inner = ackermann_closed(m, k - 1)
        if inner is None:
            return None
        outer = ackermann_calls(m - 1, inner)
        if outer is None:
            return None
        total += 1 + outer
    return total


def ensure_recursion_limit(m, n):
    """The recursion for A(m, n) nests about A(m, n) frames deep; CPython's
    default limit of 1000 already fails at A(3, 7) = 1021."""
    value = ackermann_closed(m, n)
    needed = (value if value is not None else 0) + 1000
    if sys.getrecursionlimit() < needed:
        sys.setrecursionlimit(needed)


VARIANTS = [("recursive", ackermann), ("iterative", ackermann_iterative)]


def bench_one(name, fn, m, n, trials, writer=None):
    ensure_recursion_limit(m, n)
    expected = ackermann_closed(m, n)
    calls = ackermann_calls(m, n)

    # Warmup run, which also calibrates how many calls one trial needs.
    t0 = time.perf_counter()
    result = fn(m, n)
    first = time.perf_counter() - t0
    if result != expected:
        raise AssertionError(f"{name} A({m}, {n}) = {result}, expected {expected}")

    reps = 1
    if first < MIN_TRIAL_SECONDS:
        reps = min(MAX_REPS, math.ceil(MIN_TRIAL_SECONDS / max(first, 1e-9)))
    if first > SLOW_CALL_SECONDS:
        trials = min(trials, 3)

    samples = []
    gc_was_enabled = gc.isenabled()
    gc.disable()
    try:
        for _ in range(trials):
            start = time.perf_counter()
            for _ in range(reps):
                fn(m, n)
            samples.append((time.perf_counter() - start) / reps)
    finally:
        if gc_was_enabled:
            gc.enable()

    median = statistics.median(samples)
    ns_per_call = median * 1e9 / calls if calls else 0.0
    print(f"{name:<9} A({m},{n:2d}) = {result:<10} calls {calls:<12} "
          f"median {median:.6e} s  min {min(samples):.6e} s  "
          f"({trials} trials x {reps} reps)  {ns_per_call:.2f} ns/call", flush=True)
    if writer is not None:
        writer.write(f"python,{name},{m},{n},{result},{calls},{reps},{trials},"
                     f"{median:.9e},{min(samples):.9e},{statistics.fmean(samples):.9e},"
                     f"{ns_per_call:.4f}\n")
        writer.flush()


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("pair", nargs="*", type=int, metavar="M N",
                        help="evaluate A(M, N) once instead of running the grid")
    parser.add_argument("-t", "--trials", type=int, default=7)
    parser.add_argument("-o", "--csv", help="write results to this CSV file")
    parser.add_argument("-f", "--full", action="store_true",
                        help="also run A(4, 1) (very slow in Python)")
    args = parser.parse_args(argv)

    if args.pair:
        if len(args.pair) != 2 or min(args.pair) < 0:
            parser.error("expected two nonnegative integers M N")
        m, n = args.pair
        ensure_recursion_limit(m, n)
        t0 = time.perf_counter()
        value = ackermann(m, n)
        elapsed = time.perf_counter() - t0
        print(f"A({m}, {n}) = {value}  ({ackermann_calls(m, n)} calls, {elapsed:.6f} s)")
        return 0
    if args.trials < 1:
        parser.error("--trials must be at least 1")

    pairs = DEFAULT_PAIRS + (FULL_PAIRS if args.full else [])
    writer = open(args.csv, "w") if args.csv else None
    try:
        if writer is not None:
            writer.write("language,variant,m,n,result,calls,reps,trials,"
                         "median_s,min_s,mean_s,ns_per_call\n")
        for name, fn in VARIANTS:
            for m, n in pairs:
                bench_one(name, fn, m, n, args.trials, writer)
    finally:
        if writer is not None:
            writer.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
