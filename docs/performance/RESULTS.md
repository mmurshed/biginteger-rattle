# Performance plan results

Base `23d5fac`. Host: **Apple Silicon (arm64 Darwin)**. No x86-64 Linux host, so no Rattle compile, no `bazel build`, no proof checks, no machine-code runs and no `timing` binary. Every result below is a **Rust candidate measured on the checked twin, one thread unless stated; target verification pending.** The Mac M1 prototype numbers in `docs/performance/PROBES.md` are historical and were not used as acceptance evidence.

## Verdict per task

| Task | Decision | Verification status |
|---|---|---|
| P0 control | done | control binary and baselines saved; test suite green on control |
| P1 decimal setup skip, output reserve | **keep** | unproved crate; vectors and driver pass; mutation caught |
| P2 equal-length add/sub | **keep** (add); sub kept in the same branch, 1,024 band **inconclusive** | unproved crate; vectors pass; mutation caught |
| P3 one-word extended GCD | **keep** | unproved crate; vectors pass; mutation caught |
| P4 sqrt base case | **keep** | unproved crate; vectors pass; mutation caught |
| P5a signed scaled difference | **keep** | unproved crate; twin unit tests pass; unit mutation caught |
| P5b Lehmer apply substitution | **keep** | unproved crate; vectors pass; mutation caught |
| P6 binomial prime loop | **keep** (100000/50000 band narrow) | unproved crate; vectors pass; mutation caught |
| P7a Newton for long quotients | **defer** (data only; predicate candidate, no code applied) | proved `div`; target decision required |
| P7b exact-division cutoff | **defer** (data only) | proved `div`; `timing divexact` arm needs a proof host |
| P8 first schoolbook row | **keep as patch** `docs/performance/patches/P8-first-row.patch`, not applied | proved `limbs`; proof text not written; Rust candidate |
| P9a direct-transform scratch | **keep as patch** `docs/performance/patches/P9a-direct-scratch.patch`, not applied | proved `mul`; Rust candidate |
| P9b modular-power scratch reuse | **defer, not implemented** | needs new public wrappers in proved `mul`; not justified without a measured need |
| P10a Toom-3 square reuse | **not implemented** | proved `mul`; no experiment run |
| P10b transform/pool thresholds | **reject** (keep default 2,400) | Rust candidate sweep, no reproducible gain |
| P10c large decimal formatting reciprocal | **not implemented** | open; no experiment run |
| P10d BigDecimal equal-scale paths | **not implemented** | open; the timed bench cases the plan requires first were not added |

## Changed files (kept in the working tree)

- `bigint/src/text.rt`: P1 (early return before `powers`, empty list for the leaf, checked single reserve).
- `bigint/src/lib.rt`: P2 (`add_n` / `sub_n` on the heap equal-length path, with `assert!` on the zero borrow).
- `numtheory/src/gcd.rt`: P3 (`extended_word` with checked `i128` rows and `None` fallback, `from_i128`), P5a (`scaled_difference`, `scaled_fill`), P5b (`apply` substitution), `#[cfg(test)]` reference tests.
- `numtheory/src/roots.rt`: P4 (`sqrt_u128` estimate + Newton + at most two corrections, bitwise fallback `sqrt_u128_bitwise`, stack `from_u128`).
- `numtheory/src/combinatorics.rt`: P6 (prime above `n-k` pushed once; `p*p > n` one test).
- `oracle/vectors.cpp`: decimal boundary places 7/8/9, 1215–1217, 2431–2433, 21–23-limb decimals (P1); equal-length carry/borrow/cancel `EqualLength` (P2); one-word `Gcds` boundary pairs (P3); prime-square and small-k binomials (P6).

No proved crate (`limbs`, `mul`, `div`) is changed in the tree. `bazel` proof status of the kept changes is unknown: the changed crates are unproved, but the Rattle compiler has not compiled them. Rattle-only constructs to check on x86: `i128` checked ops, `assert!` messages, `#[cfg(test)]` modules, `unsafe`-free code.

## Commands run

- `tools/toolchain.sh`, `tools/test.sh` (control and final); `tools/check.sh` ran inside it (AnTT admitted all specs).
- Baselines: `tools/bench.py --threads one --rounds 7 --csv build/perf/before-one.csv` and `--threads all ... before-all.csv`.
- Paired comparison: `build/perf/paired.py OLD NEW CASES THREADS MS OUT PAIRS` (7 alternating pairs, checksum check per case, median ratio and wins). Evidence copied to `docs/performance/evidence/`.
- Variant trees: `build/variants/make.py` (HEAD plus one task), `build/variants/build_all.sh`.
- Requests and bytes: `build/perf/count_patch.py` on variant trees, `count_run.sh` (`docs/performance/evidence/requests.csv`).
- Mutations: `build/perf/plants.sh`, `plants2.sh`, plus an unit mutation of the odd-parity output with `tools/twin.py test`.

## Results, one thread (ratio = new/old, median of 7 pairs; wins out of 7)

Primary and guard cases from `evidence/task-*-one.csv`, `guard-all-one.csv`.

| Case | P1 print/parse | P2 add/sub | P3 xgcd | P4 sqrt | P5 gcd/xgcd | P6 binomial |
|---|---|---|---|---|---|---|
| 1 limb | print 0.64 (7/7), parse 0.59 (7/7) | | xgcd 1×1 0.20 (7/7) | sqrt 2 0.20 (7/7) | | |
| 4 limbs | print 0.55, parse 0.47 | | xgcd 4×4 0.82 | sqrt 4 0.77 | gcd 4 0.64 | |
| 16 limbs | print 0.70, parse 0.55 | add 0.98 (noise) | xgcd 0.61 | sqrt 16 0.92 | gcd 0.56 / xgcd 0.61 | |
| 64 limbs | print 0.95 (7/7), parse 1.01 | add 0.91 (7/7), sub 0.83 (7/7) | xgcd 0.60 | sqrt 64 0.94–0.97 | gcd 0.63 / xgcd 0.60 | |
| 256 limbs | print 0.99, parse 1.01 | | | sqrt 256 0.99 | gcd 0.73 / xgcd 0.69 | |
| 1,024 limbs | print 1.00, parse 1.00 | add 0.94 (7/7), **sub 0.99 (inconclusive)** | xgcd 0.77 | ~1.00 | gcd 0.81 / xgcd 0.77 | |
| 16,384 limbs | | add 0.90 (7/7), sub 0.955 (7/7) | | ~1.00 | gcd 0.89 | |
| 262,144 limbs | | add 0.87 (7/7), sub 0.88 (7/7) | | | | |
| 1000/500 | | | | | | 0.87 (7/7) |
| 10000/5000 | | | | | | 0.92 (7/7) |
| 100000/50000 | | | | | | 0.99 (5/7), narrow |

Automatic threads (`evidence/cum-all-auto.csv`): the same winners (print 1/4/16 0.67/0.57/0.68, parse 0.58/0.47/0.55, add 64–262144 0.87–0.93, gcd 16–16384 0.55–0.87, xgcd 1–1024 0.20–0.80, binomial 1000/500 0.87). Unchanged paths stayed within ±3%.

**Guard cases** (`evidence/guard-all-one.csv`): print 22 0.76, 23 0.86; parse 61–63 0.80, 64 0.99, 65 1.01 (1/7); print 256 0.98, parse 256 1.00, print 16384 0.99, parse 16384 1.00; xgcd 1×2 0.98, 2×1 0.995, 4×4 0.83; sub 1×1 1.00, 4×4 0.99, 16×16 0.90; add 1×1 1.00, 16×16 0.98; gcd 1×4 0.89, 4×1 0.90; binomial 5000/32 and 5000/40 0.82. **No guard repeats a slowdown above 3 %.**

Measured losses and noise: `parse 256` 1.022 (0/7) on the baseline-vs-baseline sanity run and `factorial 100000` 1.03 in one run were noise (not touched by the change, not repeated). `sub 1024` is the only primary band below the 5 % gate.

## Requests and bytes (one warm call, `evidence/requests.csv`)

| Case | control | kept |
|---|---|---|
| gcd 1024×1024 | 45,534 req / 17,897,512 B | 16,147 req / 11,494,968 B (P5) |
| xgcd 1024×1024 | 45,206 req / 30,929,520 B | 16,168 req / 15,578,872 B (P5) |
| gcd 256, 64, 16 | 3,972 / 1,012 / 256 req | 1,138 / 290 / 74 req (P5) |
| print 4 limbs | 12 req / 436 B | 5 req / 241 B (P1) |
| parse 4 limbs | 6 req / 208 B | 2 req / 80 B (P1) |
| xgcd 1×1 | 2 req / 24 B | 0 req (P3) |
| sqrt 2 limbs | 1 req / 16 B | 0 req (P4) |
| add 1,024 limbs | 1 req / 8,200 B | 1 req / 8,200 B (P2: one allocation before and after) |
| P9a mul 262,144² | 21 req / 62,915,104 B | 20 req / 54,526,016 B (candidate) |
| P9a sqr 262,144 | 15 req / 44,040,736 B | 14 req / 35,651,648 B (candidate) |

Peak RSS was not measured. The requested-byte figures are cumulative, with no deduction for frees.

## Mutation outcomes (planted in a tree, restored, `build/perf/plants*.sh`)

| Change | Mutation | Observed |
|---|---|---|
| P1 | flip one bit of `read_piece` | 460 wrong, decimal/signed |
| P2 | drop the carry of equal-length `add_n` | 89 wrong |
| P3 | sign of `x` in the one-word helper | 2,390 wrong (GCD-only check would pass; coefficient check catches it) |
| P4 | returned root `^ 1` only | 122 wrong (`sqrt_rem`) |
| P5b | second coefficient of xgcd negated | 364 wrong |
| P5a | odd-parity output of `apply` negated | unit test `apply_gives_both_parities_of_the_reference` fails |
| P6 | `>` → `>=` in residue test | 67 wrong |
| P8 | drop first-row carry | 383 wrong |

Both `tools/test.sh` runs end green after restore. The vector counts grew from 58,501 / 59,943 / 38,512 / 36,313 (control) to 58,501 / 68,001 / 131,200 / 36,313 (kept changes); the core count rose to 63,245 in the P8 variant only.

## P7 (defer): division sweeps (Rust twin, one thread, 3 runs, `evidence/p7a-run*.txt`)

- **P7a.** Newton/Auto ratio falls with quotient block count. It wins at divisor ≥256 with ≥16 blocks, ≥384 with ≥4 blocks, and ≥512 with ≥4 blocks (e.g. 16,383×256 = 0.84, 8,703×512 = 0.65, 4,351×256 = 0.91). It loses at 128-limb divisors at every count tested, and at 192–256 with 1–8 blocks. Requests for Newton were not measured. **Defer**: the cutoff belongs to the target.
- **P7b.** `evidence/p7b-raw.txt`. Blockwise beats schoolbook when the quotient is at least twice the divisor and the divisor is at least 256, and also at divisor ≥448 with equal quotient. It loses at equal quotient for divisors 256–384 (1.40 at 256). Candidate predicate: `d >= 448 || (q >= 2d && d >= 256)`. **Defer**. Requested bytes rise, as the plan notes. The `timing divexact` arm needs a proof-capable host.

## P8 (keep as patch, proof pending)

Candidate `docs/performance/patches/P8-first-row.patch`: first row by `mul_1` into `r[..a]` with carry at `a.len()`, `clear` only when `b` is empty. Driver adds dirty all-ones and alternating destinations. Mutation caught (383 wrong). One-thread: `mul 256×1` 0.66 (7/7), `1×256` 0.96, `1024×16` 0.97, `16×1024` 0.96, `1×1` 0.79, `8×8` 0.92. Guard squares, divexact, gcd, powmod, factorial within ±2%. The initialized-prefix law is **not written**, so this patch is not applicable under `bazel build //limbs` until the AnTT law and proof are done.

## P9a (keep as patch, proof pending)

Candidate `docs/performance/patches/P9a-direct-scratch.patch`: `mul_into` and `sqr_into` skip the scratch allocation when `transforms` would take the direct path. Added twin unit test over dirty destinations for the lopsided, 23/24, 39/40, 79/80/81, 159/160, 167/168, 199/200/201 sizes passes. Requests 262,144² drop by exactly one (21→20), bytes match the plan figure exactly. Timing one-thread: 262,144² 1.02 first then **0.98 (8/11)** on retest; 65,536² 0.98; squares 0.99. No reproducible slowdown.

## P9b, P10a, P10c, P10d (not done)

Not implemented this session. P9b needs public scratch-accepting wrappers in proved `mul`, and the plan allows deferral without a measured requirement. P10a (Toom-3 square) needs proof work in proved `mul` and has no experiment yet. P10c (per-conversion `Divider`) and P10d (BigDecimal borrowed equal-scale paths and the timed bench cases the plan asks for first) have no experiment yet.

## P10b (reject: keep default)

`evidence/p10b-raw.txt`, threads 2, balanced `n × n` at 1100–2400. Lowering the threaded transform threshold to 1200 wins at 1100/1199/1200 (0.82–0.92) and loses at 1250/1300 (1.18–1.26). No consistent adjacent band, so the default 2,400 stays. Three runs per setting; sample noise at two threads is about ±5 %.

## Not verified

- Nothing was compiled by Rattle, proven, or run on x86-64 Linux, including `tools/kernels.py`, `tools/unproved.py`, `bazel build //...`, and any `timing` run.
- Peak RSS not measured for any case.
- Second-session repeats with different seeds were not run; the bench seeds are fixed per size.
- The P2 `sub` 1,024 band and the P6 100,000 band are inconclusive.

## Remaining work

1. On x86-64 Linux: `tools/unproved.py drive`, `bazel build //limbs //mul //div //timing`, `tools/kernels.py`, `tools/bench.py --rattle` for one and all threads, and the full `bazel build //...`.
2. Apply P8 only after its AnTT law and `Basecase` proof are written and the proof builds; apply P9a only with the same proof check.
3. P7a/P7b: measure on the target and decide the predicates and memory cost there.
4. P9b, P10a, P10c, P10d: run as planned on a target host with the listed benches added first.
