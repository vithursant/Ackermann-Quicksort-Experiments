# Ackermann-Quicksort-Experiments

Analysis of recursion in C and Python for the Ackermann function and the quicksort algorithm.

_This piece of work accompanies the CIS*6650 - A Study of Programming Languages Final Assignment, a course taught by [Dr. Michael Wirth](https://www.uoguelph.ca/computing/people/michael-wirth)._

Both algorithms are implemented the same way in C and in Python, run on identical inputs, and timed with the same methodology, so the two languages can be compared row by row.

## Table of Contents
* [Key findings](#key-findings)
* [Quick start](#quick-start)
* [Repository layout](#repository-layout)
* [Ackermann function](#ackermann-function)
* [Quicksort algorithm](#quicksort-algorithm)
* [Methodology](#methodology)
* [Results](#results)
* [Notes on the 2018 results](#notes-on-the-2018-results)
* [References](#references)

## Key findings

Measured on an Apple M5 Max (macOS, Apple clang 21 with `-O2`, CPython 3.14); full tables under [Results](#results).

* **Quicksort is O(n log n) on random input in both languages.** The fitted growth exponent (time ~ n<sup>k</sup>, n = 1,000 to 1,000,000) is k = 1.08 to 1.12 for every variant in both languages, as expected for n log n. Sorting a million random keys takes 100 ms with the classic C quicksort and 625 ms with the same algorithm in Python; across variants and sizes Python is about 5 to 6 times slower.
* **The textbook quicksort is quadratic on sorted input.** On sorted and reversed input the classic variant grows with k = 1.93 to 2.03. At 10,000 sorted keys it takes 41 ms in C and 1.13 s in Python, compared with 131 µs and 2.6 ms for the hardened variant (median-of-three pivot, Hoare partition), which stays at k = 1.03 to 1.13 on every input pattern. The classic variant also recurses one level per key on such input, which exceeds CPython's default recursion limit at about 1,000 keys.
* **Python's own sort beats both quicksorts written in Python by about 6x.** `list.sort` (Timsort, implemented in C) sorts a million random integers in 97 ms, about as fast as the C quicksort, and it is far faster on presorted input, which Timsort detects in linear time.
* **Deep recursion is where C's advantage shrinks.** Python's recursive Ackermann is 12 to 19 times slower than C while the recursion stays shallow, but only 3 to 5 times slower from A(3, 3) on. There, C's cost per call rises from about 0.9 ns to between 3.3 and 6.3 ns: A(3, 3) is the first case that nests more than about 60 calls deep, which overflows the CPU's return-address predictor (see the note under [Results](#results)). C's iterative version, which does not use the call stack, overtakes the recursive one at that point and is up to 4 times faster for the deeper cases (3.7 s against 13.5 s for A(4, 1)); in Python the two versions stay within 20% of each other from A(3, 6) on.
* **CPython's recursion limit is the practical limit in Python.** The default limit of 1,000 frames fails at A(3, 7) = 1,021; with the limit raised, A(3, 10) nests about 8,190 deep and takes about 1.1 s in Python against 0.22 s in C.

## Quick start

Requirements: a C11 compiler (`cc`: clang or gcc), `make`, and Python 3.9 or newer. The experiments and tests use only the Python standard library; `make plots` creates a local `.venv` with matplotlib.

```sh
make              # build the C programs (c_ackermann/build/ackermann, c_quicksort/build/quicksort)
make test         # C unit tests under AddressSanitizer/UBSan, then the Python unit tests
make bench        # run every experiment and write results/*.csv (about 4 minutes)
make plots        # regenerate results/*.png, results/summary.md and the tables in this README
```

`make bench TRIALS=3` runs fewer trials; `make test PYTHON=python3.12` picks another interpreter. The programs can also be run on their own:

```sh
c_ackermann/build/ackermann 3 6                  # A(3, 6) = 509  (172233 calls, ...)
python3 python_ackermann/ackermann.py 3 6
c_quicksort/build/quicksort -t 3 -n 100000       # benchmark grid up to n = 100,000
python3 python_quicksort/quicksort.py -t 3 -n 10000
```

## Repository layout

```
c_ackermann/        ackermann.c (recursive, iterative, closed form, call count), benchmark driver, tests
c_quicksort/        quicksort.c (classic and hardened), gen_input.c (seeded inputs), benchmark driver, tests
common/include/     bench.h: monotonic clock and trial statistics shared by the C drivers
python_ackermann/   ackermann.py: the same functions and benchmark driver in Python
python_quicksort/   quicksort.py: the same functions, input generator and benchmark driver in Python
tests/              Python unit tests (unittest)
scripts/            plot_results.py (plots + tables), environment.sh (machine and toolchain info)
results/            CSVs from the last benchmark run, plots, summary.md, environment.txt
```

## Ackermann function

The Ackermann function, named after the German mathematician Wilhelm Ackermann, is one of the first examples of a total computable function that is not primitive recursive, and it played a part in the development of proof theory in the early 20th century. Ackermann's original function took three arguments. The version used today is the two-argument simplification by the Hungarian mathematician Rózsa Péter and the American mathematician Raphael Robinson:

$$
A(m, n) =
\begin{cases}
n + 1 & \text{if } m = 0 \\
A(m - 1, 1) & \text{if } m > 0 \text{ and } n = 0 \\
A(m - 1, A(m, n - 1)) & \text{if } m > 0 \text{ and } n > 0
\end{cases}
$$

Both languages implement:

* `ackermann(m, n)`: the recursive definition above, which is what the experiments measure.
* `ackermann_iterative(m, n)`: the same function driven by an explicit stack of pending `m` values instead of the call stack.
* `ackermann_closed(m, n)`: the closed forms A(1, n) = n + 2, A(2, n) = 2n + 3, A(3, n) = 2<sup>n+3</sup> - 3, A(4, 0) = 13 and A(4, 1) = 65,533, used to check every result.
* `ackermann_calls(m, n)`: the exact number of calls the recursion makes (for example 172,233 for A(3, 6) and 2,862,984,010 for A(4, 1)), used to report time per call.

The recursion nests about A(m, n) frames deep, so CPython's default recursion limit of 1,000 already fails at A(3, 7) = 1,021; the Python driver raises the limit to fit. In C, the value itself is the limit: A(3, n) overflows 64 bits for n > 60 and A(4, 2) has 19,729 digits, so the C driver refuses arguments whose result does not fit in a `uint64_t` instead of silently wrapping around.

**Experiment.** A(0, 6), A(1, 6), A(2, 6), A(4, 0) and A(3, n) for n = 1 to 10 in both languages, both variants; A(4, 1) in C only (it makes 2.86 billion calls, several seconds in C and minutes in Python; run it in Python with `python3 python_ackermann/ackermann.py --full`).

## Quicksort algorithm

Recursive sorting algorithms have left an indelible mark on the history of computer science. Quicksort, developed by the computing pioneer Sir Charles Antony Richard Hoare, is one of the most popular general-purpose sorting methods. Its average time complexity is O(n log n), it sorts in place, and it needs O(log n) extra space when implemented carefully.

Quicksort is a divide-and-conquer algorithm: it partitions the array around a pivot value into the elements that belong before the pivot and those that belong after it, then sorts each part recursively until every part has at most one element.

**Classic variant** (`quicksort_classic`), the textbook version with the Lomuto partition scheme, which takes the rightmost element as the pivot:

```
procedure QUICKSORT(data[], left, right)
    if left < right then
        pivotPos <- PARTITION(data[], left, right)
        QUICKSORT(data[], left, pivotPos - 1)
        QUICKSORT(data[], pivotPos + 1, right)
    end if
end procedure

procedure PARTITION(data[], left, right)
    pivot <- data[right]
    i <- left - 1
    for j = left to right - 1 do
        if data[j] < pivot then
            i <- i + 1
            swap(data[i], data[j])
        end if
    end for
    swap(data[i + 1], data[right])
    return i + 1
end procedure
```

On sorted, reversed or duplicate-heavy input every partition is maximally unbalanced, so this version takes quadratic time and recurses n levels deep.

**Hardened variant** (`quicksort`), still a recursive quicksort, with three standard fixes:

* median-of-three pivot (first, middle and last element), so sorted and reversed input split evenly;
* Hoare's original partition scheme, whose two scans both stop on keys equal to the pivot, so runs of equal keys split evenly instead of degenerating;
* recursion into the smaller part only, looping on the larger part, which bounds the recursion depth by about log<sub>2</sub> n.

Each language's library sort (`qsort` in C, `list.sort` in Python, which is Timsort) is measured as a reference point.

**Experiment.** Inputs of n = 100 to 1,000,000 keys with four patterns: `random` (uniform in [0, 1,000,000)), `sorted`, `reversed`, and `few_unique` (uniform in [0, 10)). The classic variant runs on the non-random patterns only up to n = 10,000, since beyond that it is quadratic and its recursion depth grows to n.

## Methodology

* **Same inputs in both languages.** Inputs come from the SplitMix64 generator, implemented identically in C and Python and checked against the reference output in both test suites. The seed of repetition r in trial k is `seed + k * 1000003 + r`, with `seed = 1` by default.
* **Clock.** Monotonic wall-clock time (`clock_gettime(CLOCK_MONOTONIC)` in C, `time.perf_counter()` in Python). Python's garbage collector is paused while timing.
* **Warmup and calibration.** One untimed warmup run per configuration. Its duration sets how many repetitions one trial needs to last at least 20 ms (capped at 200,000 keys per quicksort trial), so even sub-microsecond calls are measured well above the clock resolution.
* **Trials.** 7 trials per configuration (3 when a single run takes over a second); the tables report the median, and the CSVs also hold the minimum and mean.
* **Only the algorithm is timed.** Input generation, copying and verification happen outside the timed region. Every sorted array is compared against the library sort, and every Ackermann value against its closed form.
* **Fresh input for every repetition.** Sorting the same array repeatedly lets the CPU's branch predictor learn it: in a first version of the driver that did so, sorts of up to 1,000 keys looked about three times faster than they are.
* **Build.** C is compiled with `-O2 -std=c11` (the 2018 build used no optimization flags).
* **Environment.** See [`results/environment.txt`](results/environment.txt). The numbers below come from a machine that was running other work at the time and whose cores come in two performance classes; macOS cannot pin a process to one class, so individual timings varied by up to about 2x between runs (A(4, 1) in C took between 7.0 s and 13.5 s). Compare ratios and growth rates rather than single absolute times.

## Results

Plots and tables are regenerated from `results/*.csv` by `make plots`.

<p align="left">
  <img src="results/quicksort_random.png" width="760" alt="Quicksort median time per sort against n on random input, C and Python">
</p>

<p align="left">
  <img src="results/quicksort_patterns.png" width="760" alt="Classic and hardened quicksort time against n for each input pattern, C and Python">
</p>

<p align="left">
  <img src="results/ackermann_a3n.png" width="560" alt="Median time to evaluate A(3, n) in C and Python, recursive and iterative">
</p>

**Why the C recursion slows down from A(3, 3).** Processors predict where a `return` goes with a small hardware stack of return addresses. When the recursion nests deeper than that stack holds, returns start being mispredicted. A minimal recursive function on the test machine costs 0.46 ns per call up to a depth of 56 and 3 to 4.6 ns per call from a depth of 64 on. A(3, n) nests about 2<sup>n+3</sup> calls deep, so A(3, 2) (depth about 30) stays under the threshold and A(3, 3) (about 60) crosses it. The iterative version keeps its stack in memory and does not depend on the predictor, which is why it overtakes the recursive one there. Python does not show the effect, since each Python-level call goes through the interpreter instead of a native call and return.

<!-- BEGIN RESULTS -->
#### Ackermann: median time per evaluation

| A(m, n) | value | calls | C recursive | C iterative | Python recursive | Python iterative | Python / C (recursive) |
|---|---:|---:|---:|---:|---:|---:|---:|
| A(0, 6) | 7 | 1 | 1.33 ns | 44.3 ns | 16.2 ns | 36.7 ns | 12x |
| A(1, 6) | 8 | 14 | 10.6 ns | 60.9 ns | 201 ns | 297 ns | 19x |
| A(2, 6) | 15 | 119 | 106 ns | 232 ns | 1.69 µs | 2.55 µs | 16x |
| A(3, 1) | 13 | 106 | 95.1 ns | 213 ns | 1.6 µs | 2.27 µs | 17x |
| A(3, 2) | 29 | 541 | 495 ns | 953 ns | 7.46 µs | 11.2 µs | 15x |
| A(3, 3) | 61 | 2,432 | 7.95 µs | 4.81 µs | 32.6 µs | 49 µs | 4x |
| A(3, 4) | 125 | 10,307 | 51 µs | 21.5 µs | 140 µs | 212 µs | 3x |
| A(3, 5) | 253 | 42,438 | 247 µs | 88.5 µs | 656 µs | 850 µs | 3x |
| A(3, 6) | 509 | 172,233 | 1.08 ms | 326 µs | 3.1 ms | 3.45 ms | 3x |
| A(3, 7) | 1,021 | 693,964 | 3.74 ms | 1.1 ms | 14.2 ms | 14.1 ms | 4x |
| A(3, 8) | 2,045 | 2,785,999 | 15.3 ms | 3.99 ms | 62.6 ms | 57.4 ms | 4x |
| A(3, 9) | 4,093 | 11,164,370 | 62 ms | 15.4 ms | 264 ms | 232 ms | 4x |
| A(3, 10) | 8,189 | 44,698,325 | 216 ms | 73.2 ms | 1.11 s | 935 ms | 5x |
| A(4, 0) | 13 | 107 | 117 ns | 218 ns | 1.58 µs | 2.29 µs | 14x |
| A(4, 1) | 65,533 | 2,862,984,010 | 13.5 s | 3.65 s | n/a | n/a | n/a |

Cost per call of the recursive version at A(3, 10): C 4.83 ns, Python 24.73 ns.

#### Quicksort: median time per sort, random input

| n | C classic | C hardened | C stdlib | Python classic | Python hardened | Python stdlib |
|---:|---:|---:|---:|---:|---:|---:|
| 100 | 3.48 µs | 4.58 µs | 5.03 µs | 17.7 µs | 23.4 µs | 2.96 µs |
| 1,000 | 52.2 µs | 64 µs | 75.4 µs | 285 µs | 323 µs | 43.7 µs |
| 10,000 | 692 µs | 809 µs | 998 µs | 3.78 ms | 3.89 ms | 586 µs |
| 100,000 | 8.64 ms | 9.93 ms | 12.3 ms | 46.9 ms | 46.1 ms | 7.71 ms |
| 1,000,000 | 100 ms | 115 ms | 144 ms | 625 ms | 574 ms | 96.7 ms |

#### Quicksort: median time per sort by input pattern, n = 10,000

| pattern | C classic | C hardened | C stdlib | Python classic | Python hardened | Python stdlib |
|---|---:|---:|---:|---:|---:|---:|
| random | 692 µs | 809 µs | 998 µs | 3.78 ms | 3.89 ms | 586 µs |
| sorted | 41 ms | 131 µs | 73.7 µs | 1.13 s | 2.6 ms | 18.4 µs |
| reversed | 33.8 ms | 115 µs | 259 µs | 792 ms | 2.65 ms | 20.7 µs |
| few_unique | 2.91 ms | 318 µs | 217 µs | 44.4 ms | 3.44 ms | 341 µs |

#### Quicksort: fitted growth exponent k in time ~ n^k

n log n shows up as k slightly above 1; quadratic behavior as k near 2.

| variant | pattern | sizes | C | Python |
|---|---|---|---:|---:|
| classic | random | 1,000 to 1,000,000 | 1.09 | 1.11 |
| classic | sorted | 100 to 10,000 | 1.94 | 2.03 |
| classic | reversed | 100 to 10,000 | 1.93 | 2.02 |
| classic | few_unique | 100 to 10,000 | 1.53 | 1.71 |
| hardened | random | 1,000 to 1,000,000 | 1.09 | 1.08 |
| hardened | sorted | 1,000 to 1,000,000 | 1.10 | 1.08 |
| hardened | reversed | 1,000 to 1,000,000 | 1.13 | 1.09 |
| hardened | few_unique | 1,000 to 1,000,000 | 1.03 | 1.06 |
| stdlib | random | 1,000 to 1,000,000 | 1.09 | 1.12 |
| stdlib | sorted | 1,000 to 1,000,000 | 1.09 | 1.18 |
| stdlib | reversed | 1,000 to 1,000,000 | 1.05 | 1.23 |
| stdlib | few_unique | 1,000 to 1,000,000 | 0.99 | 1.02 |

<!-- END RESULTS -->

## Notes on the 2018 results

The original version of this repository had bugs that affected its published numbers; they are fixed here and the old result files were replaced by `results/`:

* The C quicksort was called with `high = size` instead of `size - 1`, so it read and swapped one element past the end of the array. Even with the right bound it mixed `uint64_t` bounds with `int` indices: when the pivot ended at index 0, `j - 1` wrapped around to 2<sup>64</sup> - 1 and the next call swapped outside the array. AddressSanitizer reports heap-buffer-overflows for both; the sorted output was never checked, so this went unnoticed.
* The C quicksort's "average" never reset its running sum between array sizes, so each reported average also included the time of every smaller size.
* The C and Python programs used different partition schemes (Hoare-style with a leftmost pivot in C, Lomuto in Python) and different inputs (with and without duplicates, different ranges), so they were not comparing the same algorithm.
* The C timings used `clock()` (CPU time with microsecond resolution), so most Ackermann trials printed 0 or 1 microsecond; Python used `time.time()`. Neither did warmup or repetition for short calls.
* The Algorithm 1 figure tested `left > right` instead of `left < right`, and the Algorithm 2 figure did not return the pivot position.

## References
* G. Dötzel. A function to end all functions. Algorithm: Recreational Programming 2, pages 16–17, Feb. 1991.
* C. A. R. Hoare. Quicksort. The Computer Journal, 5(1):10–16, 1962. doi: [10.1093/comjnl/5.1.10](https://doi.org/10.1093/comjnl/5.1.10).
* A. R. Meyer and D. M. Ritchie. The complexity of loop programs. In Proceedings of the 1967 22nd National Conference, ACM '67, pages 465–469, New York, NY, USA, 1967. ACM. doi: [10.1145/800196.806014](https://doi.org/10.1145/800196.806014).
* R. Péter. Konstruktion nichtrekursiver Funktionen. Mathematische Annalen, 111(1):42–60, Dec. 1935. doi: [10.1007/BF01472200](https://doi.org/10.1007/BF01472200).
* R. M. Robinson. Recursion and double recursion. Bull. Amer. Math. Soc., 54(10):987–993, 1948. URL https://projecteuclid.org/euclid.bams/1183512393.
* G. L. Steele, D. Lea and C. H. Flood. Fast splittable pseudorandom number generators. OOPSLA 2014. doi: [10.1145/2660193.2660195](https://doi.org/10.1145/2660193.2660195).
* T. H. Cormen, C. E. Leiserson, R. L. Rivest and C. Stein. Introduction to Algorithms, 3rd edition, MIT Press, 2009 (Lomuto partition: Section 7.1; Hoare partition: Problem 7-1).
