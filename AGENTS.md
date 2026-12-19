# Working in this repository

This is a port of the BigMath C++ library (`oracle/biginteger`, a submodule) to Rattle, with every routine proved against one specification.

Rattle is not Rust, and AnTT is not Lean or Agda. Read the matching skill before you write any.

| To write | Read |
|---|---|
| Rattle code, contracts or proofs (`.rt` files, `proofs/`) | `.claude/skills/rattle/SKILL.md`, then the one below |
| AnTT definitions or laws (`.antt` files) | `.claude/skills/antt/SKILL.md` |

Paths in the skills start at Rattle's repository. Here that is `.toolchain/rattle/`, which `tools/toolchain.sh` fetches.

## Layout

| Path | Contents |
|---|---|
| `bigspec/specs/` | The specification: `Number.antt` says what limbs mean, `Claims.antt` what each routine claims, `Laws.antt` the laws of `value` |
| `limbs/` | The limb kernels, with the step of each loop as a law in `specs/Steps.antt` |
| `limbs_check/` | An unproved driver that runs the kernels over the test vectors |
| `oracle/` | The C++ library, `vectors.cpp` that prints test vectors from it, and `check_vectors.py` |
| `check/` | One AnTT project for each `specs/` folder, so that AnTT can check it without the Rattle compiler |
| `tools/` | The scripts below |

## What checks what

| Command | Host | What a pass says |
|---|---|---|
| `tools/check.sh` | any | AnTT admits every definition and law under a `specs/` folder, with no hole |
| `tools/vectors.sh` | any | The C++ library's vectors agree with Python's integers |
| `tools/rust_twin.sh` | any | The code under `src/`, compiled as plain Rust without its contracts, agrees with the vectors |
| `bazel build //...` | x86-64 Linux | Everything: the contracts, the loop invariants and the proofs |

Only the last is a verdict on the code. The Rattle compiler runs on x86-64 Linux alone, so on another host say which of these you ran, and don't call code proved.

## Rules

- `bigspec/specs/Claims.antt` is what the port promises. Never weaken a claim, strengthen a `requires`, or add `proved = False`, `unproved` or `axioms` to get a pass. `limbs_check` is the one unproved crate, since it is a test driver.
- Put the mathematics in laws under `specs/` that cite no goal, so that `tools/check.sh` covers them on any host and a goal's answer is a line or two.
- Write kernels on slices and indices, with `split_at_mut` and the `carrying_*` methods. A raw pointer needs a proof by hand.
- Port an algorithm, not its C++ text. The C++ source says what to compute and where the thresholds are.
- Add a crate to `check/` when it gets a `specs/` folder, and add its operations to `oracle/vectors.cpp` and its driver before its proofs.
- A file that starts with `NOT YET CHECKED` has not been through the Rattle compiler. Take the line out when `bazel build` passes.
- After a proof passes, break the code or the law on purpose and see the check fail.
