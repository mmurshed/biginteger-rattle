# Local performance evidence

These measurements support the [implementation plan](../../PERFORMANCE_PLAN.md). They are exploratory runs on an Apple M1 Max. The production target is Rattle on x86-64 Linux. No threshold, proof or published benchmark changed as part of this study.

## What was measured

- [baseline.csv](baseline.csv) contains the 130 default cases for revision `23d5fac173aad53d96fad862c31412243e30dcb2`. The command was `tools/bench.py --threads one --rounds 5 --csv baseline.csv`. All four columns agreed on the benchmark checksums. Each timing column contains medians in ns. The checked Rust twin is `port (ns)`. The ratios printed by this command use the unchecked twin.
- [paired.csv](paired.csv) contains 159 comparisons of **12 independent variants** against unmodified checked Rust, including 131 one-thread and 28 automatic-thread comparisons. The variants were made in disposable copies of generated Rust. Each row holds the seven control and seven candidate times in ns. The two executables ran in separate processes, alternating which went first in each pair. Each process ran a batch of cases, with a minimum of 12 ms per timed case. The candidate and control used the same input per size in all rounds. The operands were generated before timing. Each cell includes the normal result construction and drop.
- `median_ratio` is the median of seven candidate/control ratios, rounded to four decimals. A value of 0.80 means 20% less elapsed time on that case. `wins` counts pairs below 1. Use this ratio instead of dividing the two median columns. No rounds were discarded. Exact times vary with scheduling and power state. Some rows have outliers. Seven repeats of one input do not establish coverage of other input distributions.
- `mode=all` passes 0 to `mul::set_threads`. This requests the pool default, usually three quarters of available parallelism rounded up. It does not guarantee that a given shape used workers. The operating system chose the cores.
- The `hash` column is hexadecimal text. Every paired row matched the control and separately matched both native implementations on the same inputs. Hashes cover what `bench/src/main.rs` and `oracle/bench.cpp` emit. They omit signs for magnitude hashes, both Bézout coefficients for `xgcd`, and the root for `sqrt`.
- Request counts and byte totals are from a separate, untimed run. The Rust probe delegated to `System`, counting `alloc`, `alloc_zeroed` and `realloc` calls and summing requested sizes, including the full new size at each reallocation. It warmed the exact closure once, reset both counters, then ran and dropped one result through `black_box`. Input setup and hash construction were outside the counters. Blank fields in automatic mode mean unmeasured. These figures describe cumulative requests, with no deduction for frees. Measure peak resident memory separately.

The machine ran arm64 Darwin 27.3.0 with rustc 1.99.0-nightly (`d453bdd8f`, pinned `nightly-2026-08-15`), Apple Clang 21.0.0, Homebrew GMP 6.3.0 and BigMath `e7a9cfd50289c94f3ddaaa22e1a7ecb995b55f93`. The clean source snapshot used the pinned toolchain and C++ submodule already present in a sibling worktree. No Rattle binary, x86 assembly or proof build ran on this host.

## How to interpret each variant

Each row below describes the entire change from the same control. In particular, the `gcd` run excludes `xword`, and `text` includes `short`. A combined release needs fresh measurements. The [plan](../../PERFORMANCE_PLAN.md) gives production safeguards and test cases that go beyond these prototypes.

| CSV name | Change made only to the disposable Rust twin | Driver groups replayed |
|---|---|---|
| `short` | Empty power list when printing at most 22 limbs or reading at most 64 pieces. Reserve `20 * a.len() + 1` bytes for nonzero decimal output. | signed, decimal |
| `text` | Also swap the two leaf buffers after each quotient or multiply-add and write the recursive high product directly into the output slice. | signed, decimal |
| `sums` | Use `add_n` and `sub_n` with fresh zeroed output only for equal lengths above 16. Check final borrow. | signed, decimal |
| `xword` | After the zero-divisor case, run Euclid on two words with two signed 128-bit coefficient pairs, returning signed inline values. | theory |
| `roots` | Floating estimate, one integer Newton average, integer corrections in both directions and two-limb remainder via `from_slice`. | theory |
| `gcd` | Replace both expressions in Lehmer `apply` with the signed scaled differences in [P5](../../PERFORMANCE_PLAN.md#p5-fuse-lehmer-updates-for-gcd-and-extended-gcd). Leave simulation, recursion and cutoffs unchanged. | theory |
| `binom` | In the sieve path push primes above `n-k` once. For remaining primes with `p*p > n` use one carry test. | theory |
| `scratch` | Check the existing top-level transform predicates before allocating recursion scratch in `mul_into` and `sqr_into`. | core |
| `power` | For the nonjoined path, place one recursion scratch tail after the existing two-width product at modulus lengths ≥24. Reuse it for every multiplication and square. The probe exposed internal recursion in the temporary twin only. Use checked wrappers for a real implementation. | theory |
| `firstrow` | Initialize an existing product buffer with `mul_1` and its carry for row zero. Clear on an empty second operand. Start `addmul_1` at row one. | core |
| `longdiv` | In Auto only, try Newton when the normalized divisor length is ≥128 and the quotient buffer is ≥4 divisor lengths. | core, signed |
| `exact` | Lower `BLOCK_THRESHOLD` from 600 to 256 to expose both sides of the crossover. | signed |

## Correctness checks performed

The unmodified driver passed the following cached groups after a fresh run of `python3 oracle/check_vectors.py` on each file. Each variant passed the groups listed above. This was a replay of existing files, without regenerating the C++ vectors. A group pass alone does not guarantee execution of a new branch.

| Group | Vector lines | Driver checks | Wrong |
|---|---:|---:|---:|
| core-3072 | 6,022 | 58,501 | 0 |
| signed-8000 | 3,394 | 59,943 | 0 |
| theory-6000 | 1,753 | 38,512 | 0 |
| decimal-0 | 2,313 | 36,313 | 0 |

Additional Python-generated inputs passed the current checker and the corresponding drivers. These included 789 signed one-word extended GCD cases, 4,264 root cases near perfect squares and the two-limb limit, 71 decimal cases around powers of ten and 115 products or squares of all-ones inputs. The control and the relevant prototypes agreed. The extended GCD reference used ordinary Euclid with both coefficients. The driver compared the coefficients as well as the identity.

Four separate compiled Rust mutants produced observable mismatches and exit status 1. Flipping the single-word coefficient sign gave 10 wrong checks, negating the general extended GCD coefficient gave 615, flipping the low bit of the returned base-case root gave 122, and flipping a parsed decimal piece bit gave 690. None of these mutations were made to tracked sources.

## Repeating a comparison on a new build

Use two saved executables of the **same** kind. Use the normal benchmark first to check against C++ and GMP. The following optional command compares just the two saved builds using the recorded case list. It needs only Python 3 and the two binaries. Run it at the repository root. Set `GROUP` to a CSV name, `MODE` to `one` or `all`, and `OUT` to a new file. Use `timing` only for groups containing exclusively mul, sqr and div. Where the file has no automatic-thread rows for a group, the command uses the one-thread size list with the automatic thread setting. The default 20 ms is for reassessment. Set `MS=12` to match the exploratory duration.

```sh
mkdir -p build/perf
OLD=build/perf/old NEW=build/perf/new GROUP=short MODE=one OUT=build/perf/short-one.csv python3 - <<'PY'
import csv, math, os, statistics, subprocess
from pathlib import Path

mode = os.environ["MODE"]
threads = {"one": "1", "all": "0"}[mode]
group = os.environ["GROUP"]
duration = os.environ.get("MS", "20")
with open("docs/performance/paired.csv") as src:
    rows = [r for r in csv.DictReader(src) if r["variant"] == group]
chosen = [r for r in rows if r["mode"] == mode] or [r for r in rows if r["mode"] == "one"]
cases = [" ".join([r["operation"], r["n"], r["m"]]) for r in chosen]
if not cases or len(cases) != len(set(cases)):
    raise SystemExit("empty group or duplicate case")
binaries = [str(Path(os.environ[k]).resolve(strict=True)) for k in ("OLD", "NEW")]
if binaries[0] == binaries[1]:
    raise SystemExit("provide two distinct saved binaries")
hashes = {}
def run(index):
    args = [binaries[index], threads, duration]
    result = subprocess.run(args, input="\n".join(cases)+"\n", text=True,
                            stdout=subprocess.PIPE, check=True, timeout=300)
    found = {}
    for line in result.stdout.splitlines():
        op, n, m, ns, checksum = line.split()
        key = " ".join([op, n, m])
        time = float(ns)
        if key in found or not math.isfinite(time) or time <= 0:
            raise SystemExit(f"invalid row {line}")
        if hashes.setdefault(key, checksum) != checksum:
            raise SystemExit(f"checksum mismatch for {key}")
        found[key] = time
    if set(found) != set(cases):
        raise SystemExit("missing or unexpected cases")
    return found
samples = {case: [] for case in cases}
for turn in range(7):
    pair = {i: run(i) for i in (turn % 2, 1 - turn % 2)}
    for case in cases:
        samples[case].append((pair[0][case], pair[1][case]))
with open(os.environ["OUT"], "x", newline="") as dest:
    out = csv.writer(dest)
    out.writerow(["case", "hash", "median_ratio", "wins"] +
                 [f"{side}_{i}_ns" for i in range(1, 8) for side in ("old", "new")])
    for case, pairs in samples.items():
        ratios = [b/a for a, b in pairs]
        row = [case, hashes[case], statistics.median(ratios), sum(r < 1 for r in ratios)]
        out.writerow(row + [x for pair in pairs for x in pair])
        print(case, round(row[2], 4), row[3], "of 7")
PY
```

The command checks agreement between builds. For extra cases outside the default table, pass the identical case lines to `build/bench-one/bench bigmath 1` and `build/bench-one/bench gmp 1` and compare the last field by key. The main plan also requires untimed checks of the complete outputs.
