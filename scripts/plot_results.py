#!/usr/bin/env python3
"""Turn the benchmark CSVs in results/ into plots and Markdown tables.

    python3 scripts/plot_results.py            # plots + results/summary.md + README tables
    python3 scripts/plot_results.py --no-plots # tables only (no matplotlib needed)

The README section between the BEGIN/END RESULTS markers is regenerated from
the same tables, so the numbers in the README always match results/*.csv.
"""

import argparse
import csv
import math
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RESULTS = os.path.join(ROOT, "results")
README = os.path.join(ROOT, "README.md")
BEGIN, END = "<!-- BEGIN RESULTS -->", "<!-- END RESULTS -->"

# Categorical slots 1-4 of the reference palette (light mode), in fixed order.
SERIES = ["#257de0", "#f47230", "#00b894", "#f2a600"]
TEXT, TEXT_2, GRID = "#191919", "#666666", "#e6e6e6"

PATTERNS = ["random", "sorted", "reversed", "few_unique"]
VARIANTS = ["classic", "hardened", "stdlib"]
LANGS = [("c", "C"), ("python", "Python")]


def read_csv(name):
    path = os.path.join(RESULTS, name)
    if not os.path.exists(path):
        sys.exit(f"missing {path}; run `make bench` first")
    with open(path, newline="") as f:
        return list(csv.DictReader(f))


def fmt_time(s):
    if s is None:
        return "n/a"
    for unit, scale in (("s", 1), ("ms", 1e-3), ("µs", 1e-6), ("ns", 1e-9)):
        if s >= scale:
            return f"{s / scale:.3g} {unit}"
    return f"{s / 1e-9:.3g} ns"


def slope(points):
    """Least-squares slope of log(time) against log(n)."""
    xs = [math.log(n) for n, _ in points]
    ys = [math.log(t) for _, t in points]
    mx, my = sum(xs) / len(xs), sum(ys) / len(ys)
    return (sum((x - mx) * (y - my) for x, y in zip(xs, ys))
            / sum((x - mx) ** 2 for x in xs))


def load():
    ack = {}
    for lang, _ in LANGS:
        for r in read_csv(f"{lang}_ackermann.csv"):
            ack[(lang, r["variant"], int(r["m"]), int(r["n"]))] = r
    qs = {}
    for lang, _ in LANGS:
        for r in read_csv(f"{lang}_quicksort.csv"):
            qs[(lang, r["variant"], r["pattern"], int(r["n"]))] = float(r["median_s"])
    return ack, qs


def summary(ack, qs):
    out = []
    w = out.append

    # ---- Ackermann
    pairs = sorted({(m, n) for (_, _, m, n) in ack}, key=lambda p: (p[0] != 3, p))
    w("#### Ackermann: median time per evaluation\n")
    w("| A(m, n) | value | calls | C recursive | C iterative | Python recursive "
      "| Python iterative | Python / C (recursive) |")
    w("|---|---:|---:|---:|---:|---:|---:|---:|")
    for m, n in sorted(pairs):
        row = {k: ack.get((lang, var, m, n)) for k, (lang, var) in {
            "cr": ("c", "recursive"), "ci": ("c", "iterative"),
            "pr": ("python", "recursive"), "pi": ("python", "iterative")}.items()}
        any_row = next(r for r in row.values() if r)
        t = {k: (float(r["median_s"]) if r else None) for k, r in row.items()}
        ratio = f"{t['pr'] / t['cr']:.0f}x" if t["pr"] and t["cr"] else "n/a"
        w(f"| A({m}, {n}) | {int(any_row['result']):,} | {int(any_row['calls']):,} "
          f"| {fmt_time(t['cr'])} | {fmt_time(t['ci'])} | {fmt_time(t['pr'])} "
          f"| {fmt_time(t['pi'])} | {ratio} |")
    w("")
    big = [(lang, r) for (lang, var, m, n), r in ack.items()
           if var == "recursive" and m == 3 and n == 10]
    if big:
        w("Cost per call of the recursive version at A(3, 10): " + ", ".join(
            f"{name} {float(r['ns_per_call']):.2f} ns"
            for lang, name in LANGS for l2, r in big if l2 == lang) + ".\n")

    # ---- Quicksort, random input
    sizes = sorted({n for (_, _, p, n) in qs if p == "random"})
    w("#### Quicksort: median time per sort, random input\n")
    w("| n | " + " | ".join(f"{name} {v}" for _, name in LANGS for v in VARIANTS) + " |")
    w("|---:|" + "---:|" * (len(LANGS) * len(VARIANTS)))
    for n in sizes:
        w(f"| {n:,} | " + " | ".join(fmt_time(qs.get((lang, v, "random", n)))
                                     for lang, _ in LANGS for v in VARIANTS) + " |")
    w("")

    # ---- Quicksort, input patterns at n = 10,000
    n0 = 10_000
    w(f"#### Quicksort: median time per sort by input pattern, n = {n0:,}\n")
    w("| pattern | " + " | ".join(f"{name} {v}" for _, name in LANGS for v in VARIANTS) + " |")
    w("|---|" + "---:|" * (len(LANGS) * len(VARIANTS)))
    for p in PATTERNS:
        w(f"| {p} | " + " | ".join(fmt_time(qs.get((lang, v, p, n0)))
                                   for lang, _ in LANGS for v in VARIANTS) + " |")
    w("")

    # ---- Growth rates
    w("#### Quicksort: fitted growth exponent k in time ~ n^k\n")
    w("n log n shows up as k slightly above 1; quadratic behavior as k near 2.\n")
    w("| variant | pattern | sizes | " + " | ".join(name for _, name in LANGS) + " |")
    w("|---|---|---|" + "---:|" * len(LANGS))
    for v in VARIANTS:
        for p in PATTERNS:
            cells, span = [], None
            for lang, _ in LANGS:
                # Skip n = 100, where fixed per-call costs still dominate, except
                # for the classic variant on non-random input, which stops at 10^4.
                n_min = 100 if (v == "classic" and p != "random") else 1000
                pts = sorted((n, t) for (l2, v2, p2, n), t in qs.items()
                             if (l2, v2, p2) == (lang, v, p) and n >= n_min)
                if len(pts) >= 2:
                    cells.append(f"{slope(pts):.2f}")
                    span = f"{pts[0][0]:,} to {pts[-1][0]:,}"
                else:
                    cells.append("n/a")
            w(f"| {v} | {p} | {span} | " + " | ".join(cells) + " |")
    w("")
    return "\n".join(out)


def style_axes(ax, title):
    ax.set_title(title, color=TEXT, fontsize=11, loc="left")
    for side in ("top", "right"):
        ax.spines[side].set_visible(False)
    for side in ("left", "bottom"):
        ax.spines[side].set_color(TEXT_2)
    ax.tick_params(colors=TEXT_2, labelsize=9)
    ax.grid(True, which="major", color=GRID, linewidth=0.8)
    ax.set_axisbelow(True)


def plots(ack, qs):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    line = dict(linewidth=2, marker="o", markersize=5,
                markeredgecolor="white", markeredgewidth=1)

    # 1. Random input, time vs n, per language.
    fig, axes = plt.subplots(1, 2, figsize=(10, 4), sharey=True)
    for ax, (lang, name) in zip(axes, LANGS):
        for color, v in zip(SERIES, VARIANTS):
            pts = sorted((n, t) for (l2, v2, p, n), t in qs.items()
                         if (l2, v2, p) == (lang, v, "random"))
            if pts:
                ax.plot(*zip(*pts), color=color, label=v, **line)
        ax.set_xscale("log")
        ax.set_yscale("log")
        ax.set_xlabel("n (keys)", color=TEXT_2)
        style_axes(ax, f"{name}: random input")
        ax.legend(frameon=False, fontsize=9, loc="upper left")
    axes[0].set_ylabel("median time per sort (s)", color=TEXT_2)
    fig.tight_layout()
    fig.savefig(os.path.join(RESULTS, "quicksort_random.png"), dpi=150)
    plt.close(fig)

    # 2. Input patterns: classic vs hardened, per language.
    fig, axes = plt.subplots(2, 2, figsize=(10, 7.5), sharex=True)
    for row, v in enumerate(["classic", "hardened"]):
        for col, (lang, name) in enumerate(LANGS):
            ax = axes[row][col]
            for color, p in zip(SERIES, PATTERNS):
                pts = sorted((n, t) for (l2, v2, p2, n), t in qs.items()
                             if (l2, v2, p2) == (lang, v, p))
                if pts:
                    ax.plot(*zip(*pts), color=color, label=p, **line)
            ax.set_xscale("log")
            ax.set_yscale("log")
            style_axes(ax, f"{name}: {v} quicksort")
            if row == 1:
                ax.set_xlabel("n (keys)", color=TEXT_2)
            if col == 0:
                ax.set_ylabel("median time per sort (s)", color=TEXT_2)
    axes[0][0].legend(frameon=False, fontsize=9, loc="upper left")
    fig.tight_layout()
    fig.savefig(os.path.join(RESULTS, "quicksort_patterns.png"), dpi=150)
    plt.close(fig)

    # 3. Ackermann A(3, n): time per evaluation.
    fig, ax = plt.subplots(figsize=(7, 4.2))
    for color, (lang, name) in zip(SERIES, LANGS):
        for var, ls in (("recursive", "-"), ("iterative", "--")):
            pts = sorted((n, float(r["median_s"])) for (l2, v2, m, n), r in ack.items()
                         if (l2, v2, m) == (lang, var, 3))
            if pts:
                ax.plot(*zip(*pts), color=color, linestyle=ls, label=f"{name} {var}", **line)
    ax.set_yscale("log")
    ax.set_xlabel("n in A(3, n) = 2^(n+3) - 3", color=TEXT_2)
    ax.set_ylabel("median time per evaluation (s)", color=TEXT_2)
    style_axes(ax, "Ackermann A(3, n)")
    ax.legend(frameon=False, fontsize=9, loc="upper left")
    fig.tight_layout()
    fig.savefig(os.path.join(RESULTS, "ackermann_a3n.png"), dpi=150)
    plt.close(fig)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--no-plots", action="store_true")
    parser.add_argument("--no-readme", action="store_true")
    args = parser.parse_args(argv)

    ack, qs = load()
    text = summary(ack, qs)
    with open(os.path.join(RESULTS, "summary.md"), "w") as f:
        f.write(text + "\n")
    if not args.no_plots:
        plots(ack, qs)
    if not args.no_readme:
        with open(README) as f:
            readme = f.read()
        block = f"{BEGIN}\n{text}\n{END}"
        new, count = re.subn(re.escape(BEGIN) + r".*?" + re.escape(END),
                             lambda _: block, readme, flags=re.S)
        if count != 1:
            sys.exit("README.md has no results markers")
        with open(README, "w") as f:
            f.write(new)
    print(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
