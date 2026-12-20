# biginteger-rattle

A port of the [BigMath](https://github.com/mmurshed/biginteger) C++ big-integer library to [Rattle](https://github.com/anthropics/rattle), written to be proved against one specification in AnTT.

## Where this stands

The whole library is written, and the Rattle compiler accepts all of it in a build without proofs. **No function here has passed `bazel build`, which alone gives a verdict.** The proofs of `limbs` pass Rattle's trial, and the other crates have none yet, so the first file of every crate still says `NOT YET CHECKED` or `NOT YET COMPILED` at its top, until `bazel build` passes.

What has been checked, by `tools/test.sh` on an arm64 Mac, and on x86-64 Linux as well but for the planted bugs:

| Check | Result |
|---|---|
| AnTT admits the specification, its laws and the laws of the kernels' loops | 117 declarations, none refused, no holes |
| AnTT admits the proofs that the x86-64 code of seven kernels meets its contract | 182 declarations, none refused, no holes |
| The C++ library's test vectors agree with Python's integers | 13,308 lines |
| Every crate, compiled as plain Rust with its contracts taken out, agrees with those vectors | 172,584 checks, 0 wrong |
| The driver, compiled by Rattle 3237c14 without proofs at `-O3`, agrees with those vectors, on x86-64 Linux | 172,584 checks, 0 wrong |
| `bazel run //limbs:limbs.dev`, Rattle's trial of the first crate with contracts to prove | Passes: no goal is left open |
| `bazel build //limbs`, which gives the verdict | Not finished: with 8 GB of memory it was stopped in Rattle's own `core` and `std`, before it came to `limbs` |
| Planted bugs are noticed | 36 of 38 in the code, 4 of 4 in the laws, 10 of 10 in the machine code |

The two planted bugs that were not noticed show only for rare numbers: one in the quotient of two limbs by one, for one remainder in 2^64, and one in Lehmer's step, for one value of a coefficient. Vectors drawn at random do not find such a bug. A proof does.

The plain-Rust build is a test of the algorithms, not of Rattle code: it shows that the text of each function computes the right numbers under Rust's rules, with overflow checks on. It does not show that a contract or a loop invariant holds.

## What is here

| Crate | Lines | Contents |
|---|---|---|
| `bigspec` | 316 | What limbs mean, what each routine claims, the laws of `value`, and the identities behind Karatsuba, Toom-3, division by correction and the square root |
| `limbs` | 368, and 3,991 of specifications and proofs | The kernels, in plain Rattle with contracts: sums, differences, products by a limb, shifts, comparison, the schoolbook product and square. Seven have x86-64 code too |
| `pool` | 311 | Threads that are started once and kept, and share lists of jobs |
| `mul` | 1,359 | Karatsuba, Toom-3, a transform modulo three primes with its truncated, matrix and threaded forms, and the choice among them |
| `div` | 591 | Division by a limb, Knuth's Algorithm D, divide and conquer, Newton's reciprocal with Barrett's division, Hensel's exact division, and a divisor kept for many divisions |
| `bigint` | 903 | The signed integer, held in itself up to four limbs, its operators, bytes, and decimal and hexadecimal text, short and long |
| `numtheory` | 1,179 | Modular powers, primality, the next prime, common divisors and their coefficients, rational reconstruction, roots, factorials, binomial coefficients, the Chinese remainder theorem |
| `bigdecimal` | 318 | Decimals with a scale and seven ways to round |
| `expression`, `calculator` | 493 | The expression evaluator and the program around it |
| `drive` | 572 | The program that runs every routine over the vectors |
| `bench` | 154 | The program that `tools/bench.py` times |

`limbs` is plain Rattle, where each operator is a goal to prove. The other crates are in Rattle's Rust dialect, where arithmetic that overflows panics, and have contracts on the entries of `mul` and `div` only.

## The kernels in machine code

`add_n`, `sub_n`, `mul_1`, `addmul_1`, `submul_1` and the equal-length parts of `add_assign` and `sub_assign` are `asm fn`s. Each has a loop in Rattle and x86-64 code in `limbs/specs/Code.antt`, four limbs to a turn, with `mulx` and the carry kept in the flag. The C++ library has assembly for the same rows on x86-64 and AArch64.

- **Proved:** for every input that the contract allows, the code returns what the contract says, touches only its arguments and its own frame, and restores the caller's registers. `limbs/specs/Machine/` has the proofs, which AnTT checks on any host against Rattle's model of the processor.
- **Passes the trial only:** the lines in `limbs/proofs/Lib.antt` that hand these proofs to the compiler.
- **Run on a processor, but not by Rattle:** `tools/kernels.py` has the system's assembler encode the code and compares it with plain loops. On an Intel Xeon, 146,160 tests found nothing wrong, and at 1,024 limbs the code took 0.42 to 0.59 times as long as the C++ library's kernels did before they had assembly. Rattle's own encoding has not run. Rattle uses the code only in a build whose proofs pass. Any other build, and the plain-Rust build behind the tests and other times here, runs the loops in Rattle.

## What was left out of the C++ library

- The layout with 32 bits in a 64-bit limb, and the NEON code in the transform, since Rattle targets x86-64 alone.
- Threads outside the product. `pool` serves the transform only, and what is built on it gains through that. The C++ library also splits long sums, conversions and more.
- Toom-4 and the higher Toom splits, which the C++ library's own dispatch does not use.
- The wide and overlapping forms of the transform, and the Fermat transform. One transform of a power-of-two length serves every product that fits in memory.
- The half-GCD in rational reconstruction. `gcd` and `extended_gcd` have it.
- An `Ord` on the integers, which would have to be proved lawful. `compare` serves.

Rattle has no `long double`. `from_f80_bits` and `from_f128_bits` take the bits of one instead: the 80-bit format of x86-64, and the 128-bit one of AArch64 Linux.

Where the C++ library throws, this panics, but for `BigDecimal::parse`, `reconstruct_rational` and the conversions from floating-point numbers, which return `None`.

`is_probable_prime` draws its bases from a generator seeded by the number, so a number has one answer. The C++ library draws them at random.

Long products use a transform on vectors of doubles (`mul/src/lanes.rt`), which the C++ library does not have. The transform on whole numbers (`mul/src/ntt.rt`) serves those too long for it.

Most thresholds were set from times of Rattle's own code on an AMD EPYC 9B14, in a build without proofs. The transform's are from the port through rustc on an AMD EPYC 9V45. Those of Newton's division and of `numtheory/src/modular.rt` are from an emulated x86-64 processor and are to be measured again on a real one. `BENCHMARK.md` has the times. A proved build runs the machine code, which is faster, so the thresholds of Karatsuba's product and of division are to be measured again then.

## To go on from here

1. On x86-64 Linux, `tools/toolchain.sh rattle` builds the Rattle compiler, which took three and a half hours on 16 threads.
2. Finish `bazel build //limbs` on a machine with more than 8 GB of memory. Only then does the machine code run. `bazel run //limbs:limbs.dev` is the quick check while working.
3. Give `limbs::compare` a contract on its result: `Compares` in `bigspec/specs/Claims.antt` is what it is to meet.
4. Then `mul` and `div`, whose entries already state their claims, with the identities in `bigspec/specs/Algorithms.antt`.

## Running the checks

```
git submodule update --init
tools/toolchain.sh      # fetches Rattle, and builds AnTT and a Rust compiler under .toolchain/
tools/test.sh           # every check above
tools/plant.sh FILE OLD NEW VECTORS   # plants one bug and says whether the vectors notice
tools/bench.py          # times the port, the C++ library and GNU MP
tools/unproved.py drive OUTPUT         # compiles the driver with Rattle and no proofs, on x86-64 Linux
tools/twin.py run calculator          # the calculator, compiled as plain Rust
```

`AGENTS.md` has the layout and the rules for working here.

## License

MIT, as the C++ library is. The skills under `.claude/skills/` are Anthropic's, under Apache-2.0: see the `LICENSE` and `NOTICE` there.
