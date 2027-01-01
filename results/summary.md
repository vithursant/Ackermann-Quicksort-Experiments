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

