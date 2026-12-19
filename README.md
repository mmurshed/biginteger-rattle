# biginteger-rattle

A port of [BigMath](https://github.com/mmurshed/biginteger), a C++ multi-precision library, to [Rattle](https://github.com/anthropics/rattle), with each routine proved against one specification. This is an experiment on a research preview of Rattle, and the C++ library stays the one to use.

## Status

| Piece | State |
|---|---|
| Specification (`bigspec/specs/`): `value`, `radix`, `Limbs`, the claims, 16 laws | Checked by AnTT |
| Loop steps of the five limb kernels (`limbs/specs/Steps.antt`), 14 laws | Checked by AnTT |
| Test vectors from the C++ library (`oracle/`) | Agree with Python's integers |
| Kernels `add_n`, `sub_n`, `mul_1`, `addmul_1`, `submul_1` (`limbs/src/lib.rt`) | Agree with the vectors when compiled as plain Rust. Not yet compiled by Rattle |
| Contracts, loop invariants and proofs of the kernels (`limbs/proofs/`) | Written, not yet checked |
| Everything above the kernels | Not started |

Nothing here is proved end to end yet. The Rattle compiler runs on x86-64 Linux alone, and no build of it has seen this code.

## The specification

A magnitude is a list of 64-bit limbs, the lowest first, and `value` is the number that it stands for. Every claim is a statement about `value`, so it holds for any algorithm.

```antt
abbrev pub value : List ℕ → ℕ
value [] = 0
value (limb ∷ rest) = limb + 2 ^ 64 * value rest

abbrev pub Multiplies : (a b r : List ℕ) → Type 0
Multiplies a b r = value r ≡ value a * value b

abbrev pub Divides : (a b q r : List ℕ) → Type 0
Divides a b q r = (value a ≡ value q * value b + value r) × (value r < value b)
```

Schoolbook, Karatsuba, Toom-3 and the transforms will all meet `Multiplies`, and every division `Divides`. The dispatch thresholds only choose among routines with the same contract, so they need no proof of their own.

## Getting started

```sh
git clone --recurse-submodules https://github.com/mmurshed/biginteger-rattle.git
cd biginteger-rattle
tools/toolchain.sh        # fetches Rattle at the pinned commit and builds AnTT, in about 12 minutes
tools/check.sh            # AnTT checks every specs/ folder
tools/vectors.sh          # builds the C++ library, prints test vectors, checks them with Python
tools/rust_twin.sh        # runs the kernels over the vectors, as plain Rust
```

These run on any host with a C++20 compiler, CMake and Python 3. `tools/toolchain.sh` keeps its Rust toolchain and the Rattle checkout under `.toolchain/`, and changes nothing outside this folder.

The proofs of the code need the Rattle compiler, on x86-64 Linux with AVX2 and 32 GiB of memory. Building it takes four to six hours.

```sh
tools/toolchain.sh rattle
bazel build //...                                        # proves every crate
build/oracle/vectors | bazel run //limbs_check           # runs the kernels over the vectors
```

## Order of work

1. Limb kernels, then the schoolbook product and square.
2. The number type, with its sign and its invariant that the top limb is not zero.
3. Karatsuba, Knuth's division, Toom-3, Burnikel-Ziegler, the transforms, Newton's division, and parsing and printing.

Each layer is ported without proofs first, tested against the C++ library's vectors and timed against it on one machine, and then proved. The schoolbook product and Knuth's division are proved first, since they are the plain versions that the fast ones are compared with.

## License

MIT, as for the C++ library. The skills under `.claude/skills/` are Anthropic's, under the Apache License 2.0.
