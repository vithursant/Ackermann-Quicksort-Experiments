"""Unit tests for the Python implementations (standard library only).

Run from the repository root with:  python3 -m unittest discover -s tests
"""

import contextlib
import io
import os
import random
import sys
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "python_ackermann"))
sys.path.insert(0, os.path.join(ROOT, "python_quicksort"))

import ackermann as ack  # noqa: E402
import quicksort as qs  # noqa: E402

KNOWN = {
    0: [1, 2, 3, 4, 5, 6, 7],
    1: [2, 3, 4, 5, 6, 7, 8],
    2: [3, 5, 7, 9, 11, 13, 15],
    3: [5, 13, 29, 61, 125, 253, 509],
}


class AckermannTest(unittest.TestCase):
    def test_known_values(self):
        for m, row in KNOWN.items():
            for n, expected in enumerate(row):
                with self.subTest(m=m, n=n):
                    self.assertEqual(ack.ackermann(m, n), expected)
                    self.assertEqual(ack.ackermann_iterative(m, n), expected)
                    self.assertEqual(ack.ackermann_closed(m, n), expected)

    def test_a4_0(self):
        self.assertEqual(ack.ackermann(4, 0), 13)
        self.assertEqual(ack.ackermann_iterative(4, 0), 13)

    def test_beyond_default_recursion_limit(self):
        # A(3, 7) nests 1021 deep, past CPython's default limit of 1000.
        self.assertEqual(ack.ackermann_iterative(3, 7), 1021)
        ack.ensure_recursion_limit(3, 8)
        self.assertEqual(ack.ackermann(3, 7), 1021)
        self.assertEqual(ack.ackermann(3, 8), 2045)

    def test_call_counts(self):
        calls = 0

        def counted(m, n):
            nonlocal calls
            calls += 1
            if m == 0:
                return n + 1
            if n == 0:
                return counted(m - 1, 1)
            return counted(m - 1, counted(m, n - 1))

        ack.ensure_recursion_limit(3, 8)
        for m in range(4):
            for n in range(9):
                calls = 0
                counted(m, n)
                with self.subTest(m=m, n=n):
                    self.assertEqual(ack.ackermann_calls(m, n), calls)
        self.assertEqual(ack.ackermann_calls(3, 6), 172233)
        self.assertEqual(ack.ackermann_calls(4, 1), 2862984010)

    def test_cli_single_pair(self):
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            self.assertEqual(ack.main(["2", "3"]), 0)
        self.assertIn("A(2, 3) = 9", out.getvalue())


class InputGeneratorTest(unittest.TestCase):
    def test_splitmix64_reference(self):
        # Same reference values as c_quicksort/tests/test_quicksort.c.
        self.assertEqual(qs.splitmix64(0, 3),
                         [0xE220A8397B1DCDAF, 0x6E789E6AA1B965F4, 0x06C45D188009454F])
        self.assertEqual(qs.gen_input(1, "random", 1), [0x910A2DEC89025CC1 % qs.KEY_RANGE])

    def test_patterns(self):
        n = 500
        data = qs.gen_input(n, "random", 7)
        self.assertEqual(len(data), n)
        self.assertTrue(all(0 <= x < qs.KEY_RANGE for x in data))
        self.assertEqual(qs.gen_input(n, "sorted", 7), sorted(data))
        self.assertEqual(qs.gen_input(n, "reversed", 7), sorted(data, reverse=True))
        self.assertTrue(set(qs.gen_input(n, "few_unique", 7)) <= set(range(10)))
        self.assertEqual(qs.gen_input(n, "random", 7), data)  # deterministic
        with self.assertRaises(ValueError):
            qs.gen_input(n, "nope", 7)


class QuicksortTest(unittest.TestCase):
    SIZES = (0, 1, 2, 3, 4, 5, 7, 8, 16, 31, 100, 1000)

    def inputs(self, n):
        for pattern in qs.PATTERNS:
            for seed in range(3):
                yield pattern, qs.gen_input(n, pattern, seed)
        yield "all_equal", [42] * n
        yield "organ_pipe", [i if i < n // 2 else n - i for i in range(n)]
        yield "negative_and_mixed", [random.Random(n).randint(-5, 5) for _ in range(n)]

    def check(self, fn, sizes):
        for n in sizes:
            for name, data in self.inputs(n):
                with self.subTest(fn=fn.__name__, n=n, input=name):
                    expected = sorted(data)
                    result = fn(data)
                    self.assertIs(result, data)  # sorts in place
                    self.assertEqual(data, expected)

    def test_classic(self):
        old = sys.getrecursionlimit()
        sys.setrecursionlimit(max(old, 5000))  # sorted input recurses n deep
        try:
            self.check(qs.quicksort_classic, self.SIZES)
        finally:
            sys.setrecursionlimit(old)

    def test_hardened(self):
        self.check(qs.quicksort, self.SIZES)

    def test_hardened_large_adversarial_default_recursion_limit(self):
        # Sorted, reversed and all-equal inputs of 50,000 keys: would need a
        # 50,000-frame recursion in the classic version, fine here.
        self.assertLess(sys.getrecursionlimit(), 50_000)
        for data in (list(range(50_000)), list(range(50_000, 0, -1)), [3] * 50_000):
            self.assertEqual(qs.quicksort(list(data)), sorted(data))

    def test_benchmark_driver_smoke(self):
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            self.assertEqual(qs.main(["-t", "1", "-n", "100"]), 0)
        self.assertEqual(len(out.getvalue().splitlines()), 12)  # 3 variants x 4 patterns


if __name__ == "__main__":
    unittest.main()
