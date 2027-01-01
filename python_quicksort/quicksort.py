#!/usr/bin/env python3
"""Quicksort experiments (Python).

    python3 quicksort.py [--trials T] [--max-n N] [--seed S] [--csv results.csv]

The variants, input generator, seeds, trial rules and CSV columns match the
C driver in c_quicksort/, so both languages sort exactly the same inputs.
"""

import argparse
import gc
import math
import statistics
import sys
import time

KEY_RANGE = 1_000_000   # keys are uniform in [0, KEY_RANGE)
FEW_UNIQUE_RANGE = 10   # ... or in [0, 10) for the few_unique pattern
PATTERNS = ("random", "sorted", "reversed", "few_unique")
SIZES = (100, 1_000, 10_000, 100_000, 1_000_000)

MIN_TRIAL_SECONDS = 0.02
SLOW_SORT_SECONDS = 1.0
MAX_TRIAL_ELEMENTS = 200_000   # cap on reps * n, to bound memory and input generation
REPS_STRIDE = 1_000_003        # seed of rep r in trial k: seed + k * REPS_STRIDE + r
CLASSIC_ADVERSARIAL_MAX_N = 10_000

_MASK64 = (1 << 64) - 1


# ---- Input generation ---------------------------------------------------------

def splitmix64(state, count):
    """Return `count` SplitMix64 outputs starting from `state` (same as the C code)."""
    out = [0] * count
    for i in range(count):
        state = (state + 0x9E3779B97F4A7C15) & _MASK64
        z = state
        z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & _MASK64
        z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & _MASK64
        out[i] = z ^ (z >> 31)
    return out


def gen_input(n, pattern, seed):
    """Return a list of n keys with the given pattern, deterministic in seed."""
    if pattern not in PATTERNS:
        raise ValueError(f"unknown pattern {pattern!r}")
    key_range = FEW_UNIQUE_RANGE if pattern == "few_unique" else KEY_RANGE
    data = [x % key_range for x in splitmix64(seed, n)]
    if pattern == "sorted":
        data.sort()
    elif pattern == "reversed":
        data.sort(reverse=True)
    return data


# ---- Classic: Algorithms 1 and 2 ----------------------------------------------

def _partition_lomuto(data, left, right):
    pivot = data[right]
    i = left - 1
    for j in range(left, right):
        if data[j] < pivot:
            i += 1
            data[i], data[j] = data[j], data[i]
    data[i + 1], data[right] = data[right], data[i + 1]
    return i + 1


def _quicksort_classic(data, left, right):
    if left < right:
        p = _partition_lomuto(data, left, right)
        _quicksort_classic(data, left, p - 1)
        _quicksort_classic(data, p + 1, right)


def quicksort_classic(data):
    """Textbook quicksort: Lomuto partition, last element as pivot. Sorts in
    place. Quadratic, and about len(data) frames deep, on sorted, reversed or
    duplicate-heavy input."""
    _quicksort_classic(data, 0, len(data) - 1)
    return data


# ---- Hardened: median-of-three, Hoare partition, smaller side first ------------

def _partition_hoare_m3(a, lo, hi):
    mid = (lo + hi) // 2
    # Order a[lo] <= a[mid] <= a[hi]; the median then sits at mid.
    if a[mid] < a[lo]:
        a[mid], a[lo] = a[lo], a[mid]
    if a[hi] < a[lo]:
        a[hi], a[lo] = a[lo], a[hi]
    if a[hi] < a[mid]:
        a[hi], a[mid] = a[mid], a[hi]
    pivot = a[mid]

    i = lo - 1
    j = hi + 1
    while True:
        i += 1
        while a[i] < pivot:
            i += 1
        j -= 1
        while a[j] > pivot:
            j -= 1
        if i >= j:
            return j
        a[i], a[j] = a[j], a[i]


def _quicksort(a, lo, hi):
    while lo < hi:
        p = _partition_hoare_m3(a, lo, hi)
        # Recurse into the smaller part, loop on the larger one.
        if p - lo < hi - p:
            _quicksort(a, lo, p)
            lo = p + 1
        else:
            _quicksort(a, p + 1, hi)
            hi = p


def quicksort(data):
    """Quicksort hardened against the classic worst cases: median-of-three
    pivot, Hoare partition (balanced on runs of equal keys) and recursion on
    the smaller side only (stack depth at most about log2(n)). In place."""
    _quicksort(data, 0, len(data) - 1)
    return data


def stdlib_sort(data):
    data.sort()
    return data


VARIANTS = [("classic", quicksort_classic), ("hardened", quicksort), ("stdlib", stdlib_sort)]


# ---- Benchmark ----------------------------------------------------------------

def input_seed(base, k, r):
    return base + k * REPS_STRIDE + r


def run_trial(fn, pattern, n, base_seed, k, reps):
    """Sort `reps` independently generated inputs, verify them against
    sorted() and return the seconds per sort (only the sorting is timed)."""
    inputs = [gen_input(n, pattern, input_seed(base_seed, k, r)) for r in range(reps)]
    expected = [sorted(x) for x in inputs]

    gc_was_enabled = gc.isenabled()
    gc.disable()
    try:
        start = time.perf_counter()
        for x in inputs:
            fn(x)
        elapsed = time.perf_counter() - start
    finally:
        if gc_was_enabled:
            gc.enable()

    if inputs != expected:
        raise AssertionError(f"{fn.__name__} produced a wrong result on {pattern} input, n = {n}")
    return elapsed / reps


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("-t", "--trials", type=int, default=7)
    parser.add_argument("-n", "--max-n", type=int, default=1_000_000)
    parser.add_argument("-s", "--seed", type=int, default=1)
    parser.add_argument("-o", "--csv", help="write results to this CSV file")
    args = parser.parse_args(argv)
    if args.trials < 1:
        parser.error("--trials must be at least 1")

    # The classic variant recurses n deep on sorted input.
    sys.setrecursionlimit(max(sys.getrecursionlimit(), CLASSIC_ADVERSARIAL_MAX_N + 1000))

    writer = open(args.csv, "w") if args.csv else None
    try:
        if writer is not None:
            writer.write("language,variant,pattern,n,reps,trials,median_s,min_s,mean_s,"
                         "ns_per_nlog2n\n")
        for name, fn in VARIANTS:
            for pattern in PATTERNS:
                for n in SIZES:
                    if n > args.max_n:
                        continue
                    if (name == "classic" and pattern != "random"
                            and n > CLASSIC_ADVERSARIAL_MAX_N):
                        continue

                    # Warmup run on its own seed; it also sizes the trials.
                    first = run_trial(fn, pattern, n, args.seed, 0, 1)
                    reps = 1
                    if first < MIN_TRIAL_SECONDS:
                        reps = min(math.ceil(MIN_TRIAL_SECONDS / max(first, 1e-9)),
                                   max(1, MAX_TRIAL_ELEMENTS // n))
                    trials = min(args.trials, 3) if first > SLOW_SORT_SECONDS else args.trials

                    samples = [run_trial(fn, pattern, n, args.seed, k, reps)
                               for k in range(1, trials + 1)]
                    median = statistics.median(samples)
                    ns_per = median * 1e9 / (n * math.log2(n))
                    print(f"{name:<8} {pattern:<10} n={n:<8} median {median:.6e} s  "
                          f"min {min(samples):.6e} s  ({trials} trials x {reps} reps)  "
                          f"{ns_per:.3f} ns per n*log2(n)", flush=True)
                    if writer is not None:
                        writer.write(f"python,{name},{pattern},{n},{reps},{trials},"
                                     f"{median:.9e},{min(samples):.9e},"
                                     f"{statistics.fmean(samples):.9e},{ns_per:.4f}\n")
                        writer.flush()
    finally:
        if writer is not None:
            writer.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
