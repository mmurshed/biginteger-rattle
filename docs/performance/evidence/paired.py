#!/usr/bin/env python3
"""Paired comparison of two saved bench binaries on a case list. Usage:
   paired.py OLD NEW CASES.txt THREADS(0|1|...) MS OUT.csv [PAIRS]
CASES.txt holds lines "op n m". Alternates which binary runs first; checks checksums agree."""
import csv, math, statistics, subprocess, sys

old, new, cases_path, threads, ms, out = sys.argv[1:7]
pairs = int(sys.argv[7]) if len(sys.argv) > 7 else 7
cases = [l.strip() for l in open(cases_path) if l.strip()]
hashes = {}

def run(binary):
    res = subprocess.run([binary, threads, ms], input="\n".join(cases) + "\n", text=True,
                         stdout=subprocess.PIPE, check=True, timeout=3000)
    found = {}
    for line in res.stdout.splitlines():
        op, n, m, ns, h = line.split()
        key = f"{op} {n} {m}"
        if hashes.setdefault(key, h) != h and binary == new:
            pass
        found[key] = (float(ns), h)
    return found

samples = {}
for turn in range(pairs):
    order = (old, new) if turn % 2 == 0 else (new, old)
    got = {b: run(b) for b in order}
    for key, (t_new, h_new) in got[new].items():
        t_old, h_old = got[old][key]
        if h_old != h_new:
            sys.exit(f"CHECKSUM MISMATCH {key}: {h_old} vs {h_new}")
        samples.setdefault(key, []).append((t_old, t_new))

with open(out, "x", newline="") as f:
    w = csv.writer(f)
    w.writerow(["case", "hash", "median_ratio", "wins", "old_median_ns", "new_median_ns"])
    for key, pr in samples.items():
        ratios = [b / a for a, b in pr]
        w.writerow([key, hashes[key], round(statistics.median(ratios), 4), sum(r < 1 for r in ratios),
                    statistics.median([a for a, _ in pr]), statistics.median([b for _, b in pr])])
        print(f"{key:24s} {statistics.median(ratios):.4f} {sum(r < 1 for r in ratios)}/{pairs}")
