# Implementation status

Resume point for the performance plan (`PERFORMANCE_PLAN.md`, driven by `CLAUDE_PERFORMANCE_PROMPT.md`).

## Base and environment

- Original revision: `23d5fac173aad53d96fad862c31412243e30dcb2` (branch `mmurshed/performance`).
- Oracle submodule: `e7a9cfd50289c94f3ddaaa22e1a7ecb995b55f93` (initialized in this worktree).
- Host: `Darwin arm64` (Apple Silicon). Not x86-64 Linux, so **no Rattle compiler, no `bazel build`, no proof checks, no machine-code (`tools/kernels.py`) runs**. Every proved-crate change (`limbs`, `mul`, `div`) is therefore a *Rust candidate, target verification pending*, kept as a separate reproducible patch.
- Toolchain: `tools/toolchain.sh` run; AnTT built under `.toolchain/`. Rust nightly from `.toolchain/cargo`. No bazel on host.
- Plain Rust twin: `tools/twin.py`, `tools/test.sh`, `tools/bench.py` (GNU MP present at `/opt/homebrew`).

## Start-of-work diff

`git status` at start: untracked `CLAUDE_PERFORMANCE_PROMPT.md`, `PERFORMANCE_PLAN.md`, `docs/` (including `docs/performance/PROBES.md`, `baseline.csv`, `paired.csv`). `.serena/` untracked as well (not ours; left alone).

## Task checklist

| ID | Task | Status | Decision | Verification |
|---|---|---|---|---|
| P0 | Control: tools/test.sh, bench one/all (7 rounds) | done | control kept as `build/perf/old` | test.sh on control: core 58501, signed 59943, theory 38512, decimal 36313, 0 wrong. Baselines `build/perf/before-one.csv`, `before-all.csv` |
| P1 | Decimal setup skip + output reserve | keep (print/parse 1–16 limbs) | keep | tests extended (`oracle/vectors.cpp`: 7/8/9, 1215–1217, 2431–2433 digit places; 21–23-limb decimals). Mutation: read_piece bit flip → 460 wrong. Driver 0 wrong |
| P2 | add_n/sub_n for equal lengths (heap path) | add keep; sub narrow | add keep (64–262144 all win 7/7); sub narrow: 64/16384/262144 win, 1024 only 1.2% | equal-length carry/borrow/cancel vectors added. Mutation: dropped carry → 89 wrong |
| P3 | Single-word extended GCD | keep | keep (xgcd 1×1 at 0.20, 7/7) | one-word boundary vectors added (`Gcds` section). Mutation: sign of x → 2390 wrong |
| P4 | sqrt leaf (float estimate + Newton + corrections, bitwise fallback) | keep | keep (sqrt 2: 0.20, 4: 0.77, 16: 0.92, guards ≈1.0) | Mutation: returned root ^1 only → 122 wrong |
| P5a | signed scaled difference helper | keep | keep | unit tests `scaled_difference_matches_the_reference` (twin test). Unit mutation of odd-parity result → test fails |
| P5b | Lehmer apply substitution | keep | keep (gcd 16–1024 0.55–0.81; xgcd 16–1024 0.60–0.77) | Mutation of xgcd second coefficient → 364 wrong. Request counts: pending (`build/perf/cnt-*`) |
| P6 | binomial sieve | keep (100/50 0.96, 1000/500 0.87, 10000/5000 0.93) | keep; 100000/50000 0.99 narrow | Prime-square and small-k vectors added. Mutation `>` → `>=` → 67 wrong |
| P7a | Newton choice for long quotients | defer (sweep only) | defer | `evidence/p7a-run*.txt` |
| P7b | exact-division crossover | defer (sweep only) | defer | `evidence/p7b-raw.txt` |
| P8 | mul_basecase first row (proof change) | keep as patch, not applied | patch `docs/performance/patches/P8-first-row.patch` | Rust candidate; AnTT law and proof pending |
| P9a | direct-transform scratch avoidance | keep as patch, not applied | patch `docs/performance/patches/P9a-direct-scratch.patch` | Rust candidate; proof pending |
| P9b | modular power scratch reuse | not implemented | defer | needs proved-crate public wrappers |
| P10a | Toom-3 square reuse | not implemented | — | open |
| P10b | transform threshold sweep | done | reject (keep 2400) | `evidence/p10b-raw.txt` |
| P10c | per-conversion Divider in decimal write | not implemented | — | open |
| P10d | BigDecimal equal-scale paths | not implemented | — | open; bench cases first |
| Final | RESULTS.md, test.sh, git diff --check | done (RESULTS.md written; test.sh green; diff clean) | — | `docs/performance/RESULTS.md` |

## Control artifacts

- `build/perf/old` — control bench binary (copy of `build/twin/target/release/bench` at `23d5fac`, checked twin).
- `build/perf/old-drive` — control driver binary.
- `build/perf/before-one.csv`, `build/perf/before-all.csv` — full 130-case baseline, `--rounds 7` (running at time of writing).

## Accepted changes

P1, P2 (add; sub narrow), P3, P4, P5a/P5b, P6 — all in unproved crates (`bigint`, `numtheory`), Rust twin verified. Measurements in `build/perf/task-*-one.csv` (one thread, 130 cases, 7 pairs). Cumulative: `build/perf/cum-one.csv`.

## Experimental changes kept separately

(none yet)

## Evidence paths

- `docs/performance/PROBES.md`, `baseline.csv`, `paired.csv` — prior exploration (Apple M1 Max), historical only.

## Blockers

- No x86-64 Linux host: Rattle compile, `bazel build //limbs //mul //div //timing`, proof checks, `tools/kernels.py`, Rattle benchmark (`tools/unproved.py`), target cutoffs are all open. See RESULTS.md when written for exact commands.

## Exact next command

On x86-64 Linux: `tools/unproved.py drive build/perf/drive.out` then `bazel build //limbs //mul //div //timing`. Open items: P9b, P10a, P10c, P10d (see RESULTS.md).
