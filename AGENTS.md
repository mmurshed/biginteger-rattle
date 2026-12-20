# Working in this repository

This is a port of the BigMath C++ library (`oracle/biginteger`, a submodule) to Rattle, to be proved against one specification. The code is written and tested as plain Rust. The Rattle compiler accepts all of it without proofs. `limbs`, `mul` and `div` are proved: `bazel build //limbs //mul //div` passes. No other crate has proofs: see `README.md`.

Rattle is not Rust, and AnTT is not Lean or Agda. Read the matching skill before you write any.

| To write | Read |
|---|---|
| Rattle code, contracts or proofs (`.rt` files, `proofs/`) | `.claude/skills/rattle/SKILL.md`, then the one below |
| AnTT definitions or laws (`.antt` files) | `.claude/skills/antt/SKILL.md` |

Paths in the skills start at Rattle's repository. Here that is `.toolchain/rattle/`, which `tools/toolchain.sh` fetches.

## Layout

| Path | Contents |
|---|---|
| `bigspec/specs/` | The specification: `Number.antt` says what limbs mean, `Claims.antt` what each routine claims, `Laws.antt` the laws of `value`, `Algorithms.antt` the identities behind the fast algorithms |
| `limbs/` | The limb kernels in plain Rattle, with the laws of their loops in `specs/` (`Steps`, `Loops`, `Parts`, `Shifts`, `Basecase`), and the invariants and answers in `proofs/`. `specs/Code.antt` has seven of them in x86-64 code, and `specs/Machine/` the proofs that this code meets their contracts |
| `pool/` | The kept threads. A job owns what it uses, so a job never borrows |
| `mul/`, `div/` | Products and quotients of any length, in the Rust dialect |
| `bigint/`, `numtheory/`, `bigdecimal/`, `expression/` | The signed integer and what is built on it |
| `calculator/`, `drive/`, `bench/` | Programs: the calculator, the driver that runs every routine over the test vectors, and the one that `tools/bench.py` times |
| `oracle/` | The C++ library, `vectors.cpp` that prints test vectors from it, `check_vectors.py` that confirms them with Python's integers, and `bench.cpp` that times it and GNU MP |
| `check/` | One AnTT project for each `specs/` folder, so that AnTT can check it without the Rattle compiler |
| `tools/` | The scripts below |

The crates depend on one another in this order: `bigspec`, `limbs`, `mul`, `div`, `bigint`, then the rest.

## What checks what

| Command | Host | What a pass says |
|---|---|---|
| `tools/check.sh` | any | AnTT admits every definition and law under a `specs/` folder, with no hole |
| `tools/vectors.sh GROUP MOST` | any | The C++ library's vectors of one group agree with Python's integers |
| `tools/twin.py build`, `run BINARY`, `test` | any | The code under `src/`, compiled as plain Rust without its contracts, builds and runs |
| `tools/test.sh` | any | All three of the above, with the driver over every group of vectors |
| `tools/plant.sh` | any | Whether the vectors notice one bug that you plant |
| `tools/bench.py` | any, with GNU MP | The three libraries give equal results, and how long each takes |
| `tools/kernels.py` | x86-64 Linux | The kernels' machine code, encoded by the system's assembler, agrees with plain loops on a real processor, and how long it takes |
| `tools/unproved.py PROGRAM OUTPUT` | x86-64 Linux | Rattle compiles `drive` or `bench` and all they need, with no proofs |
| `bazel build //...` | x86-64 Linux | Everything: the contracts, the loop invariants and the proofs |

Only the last is a verdict on the code. The Rattle compiler runs on x86-64 Linux alone, so on another host say which of these you ran, and don't call code proved.

`.github/workflows/x86.yml` runs all but the last on GitHub's machines. It uses paid-for minutes, so it starts only for a push to `port` whose last commit message has `[x86]` in it, or `[x86 transform]` for times alone: of what the transform serves, of powers and of factorials.

`mul/src/lanes.rt` computes with doubles, whose products are exact only while residues stay within the sizes that its comments state. Work those out again for any change to a step or a prime, and test with operands whose bits are all ones.

`tools/twin.py` takes out what Rust does not have: the contract clauses, `ghost` lines and Rattle's attributes. So write code in what Rattle and Rust share, and keep each clause on lines of its own after the signature.

## Rules

- `bigspec/specs/Claims.antt` is what the port promises. Never weaken a claim, strengthen a `requires`, or add `proved = False`, `unproved` or `axioms` to get a pass. The three programs are the only targets with `proved = False`.
- Put the mathematics in laws under `specs/` that cite no goal, so that `tools/check.sh` covers them on any host and a goal's answer is a line or two.
- Change the contract of an `asm fn`, its code in `limbs/specs/Code.antt` and its theorem in `limbs/specs/Machine/` together. The vectors test the loop in Rattle and never the machine code, so only `tools/check.sh` notices a fault there.
- Write kernels on slices and indices, with `split_at_mut` and the `carrying_*` methods. A raw pointer needs a proof by hand.
- A fast routine guesses and then corrects by ones, with the guess checked as the program runs. Then its proof needs the correction and not the quality of the guess.
- Port an algorithm, not its C++ text. The C++ source says what to compute and where the thresholds are.
- Add a crate to `check/` when it gets a `specs/` folder, and add its operations to `oracle/vectors.cpp`, to `oracle/check_vectors.py` and to the driver before its proofs.
- A file that starts with `NOT YET CHECKED` or `NOT YET COMPILED` has not been through the Rattle compiler. Take the line out when `bazel build` passes.
- After a check passes, break the code or the law on purpose and see the check fail. A planted bug that does not compile, or that changes nothing a caller can see, says nothing.
