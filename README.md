# biginteger-rattle

A port of the [BigMath](https://github.com/mmurshed/biginteger) C++ big-integer library to [Rattle](https://github.com/anthropics/rattle), written to be proved against one specification in AnTT.

## Where this stands

The whole library is written. **None of it has been through the Rattle compiler**, which runs on x86-64 Linux alone and was not available where this was written. So nothing here is proved, and the first file of every crate says `NOT YET CHECKED` or `NOT YET COMPILED` at its top.

What has been checked, by `tools/test.sh` on an arm64 Mac:

| Check | Result |
|---|---|
| AnTT admits the specification and its laws | 58 declarations, none refused, no holes |
| The C++ library's test vectors agree with Python's integers | 12,308 lines |
| Every crate, compiled as plain Rust with its contracts taken out, agrees with those vectors | 70,815 checks, 0 wrong |
| Planted bugs are noticed | 18 of 20 in the code, 4 of 4 in the laws |

The two planted bugs that were not noticed show only for rare numbers: one in the quotient of two limbs by one, for one remainder in 2^64, and one in Lehmer's step, for one value of a coefficient. Vectors drawn at random do not find such a bug. A proof does.

The plain-Rust build is a test of the algorithms, not of Rattle code: it shows that the text of each function computes the right numbers under Rust's rules, with overflow checks on. It does not show that the Rattle compiler accepts the syntax of the contracts, that a loop invariant holds, or that a library method has the signature used here. Every method name used does occur in Rattle's library.

## What is here

| Crate | Lines | Contents |
|---|---|---|
| `bigspec` | 464 with `limbs/specs` | What limbs mean, what each routine claims, the laws of `value`, and the identities behind Karatsuba, Toom-3, division by correction and the square root |
| `limbs` | 343 | The kernels, in plain Rattle with contracts: sums, differences, products by a limb, shifts, comparison, the schoolbook product and square |
| `mul` | 648 | Karatsuba, Toom-3, a transform modulo three primes, and the choice among them |
| `div` | 396 | Division by a limb, Knuth's Algorithm D, divide and conquer, Newton's reciprocal with Barrett's division |
| `bigint` | 585 | The signed integer, and its decimal and hexadecimal text, short and long |
| `numtheory` | 1,001 | Modular powers, primality, the next prime, common divisors and their coefficients, rational reconstruction, roots, factorials, binomial coefficients, the Chinese remainder theorem |
| `bigdecimal` | 318 | Decimals with a scale and seven ways to round |
| `expression`, `calculator` | 441 | The expression evaluator and the program around it |
| `drive` | 496 | The program that runs every routine over the vectors |

`limbs` is plain Rattle, where each operator is a goal to prove. The other crates are in Rattle's Rust dialect, where arithmetic that overflows panics, and have contracts on the entries of `mul` and `div` only.

## What was left out of the C++ library

- The layout with 32 bits in a 64-bit limb, the thread pool, and assembly kernels.
- Toom-4 and the higher Toom splits, which the C++ library's own dispatch does not use.
- The truncated, wide and overlapping forms of the transform, and the Fermat transform. One transform of a power-of-two length serves every product that fits in memory.
- The half-GCD. Common divisors use Lehmer's method at every size.
- The calculator's `:time`, `:load` and `:save`.
- Hensel's exact division. `div` on the signed integer serves.

Where the C++ library throws, this panics, but for `BigDecimal::parse` and `reconstruct_rational`, which return `None`.

`is_probable_prime` draws its bases from a generator seeded by the number, so a number has one answer. The C++ library draws them at random.

The thresholds are the C++ library's, measured on an Apple M1, or guesses where the algorithm differs. Nothing here has been timed.

## To go on from here

1. On x86-64 Linux, `tools/toolchain.sh rattle` builds the Rattle compiler, which takes some hours.
2. `bazel build //...` then says what the compiler makes of each crate. Expect to fix syntax and library calls first.
3. Prove `limbs` first: `limbs/proofs/` has drafts of the loop invariants for five kernels, and `limbs/specs/Steps.antt` the step of each as a law that AnTT has checked.
4. Then `mul` and `div`, whose entries already state their claims, with the identities in `bigspec/specs/Algorithms.antt`.

## Running the checks

```
git submodule update --init
tools/toolchain.sh      # fetches Rattle, and builds AnTT and a Rust compiler under .toolchain/
tools/test.sh           # every check above
tools/plant.sh FILE OLD NEW VECTORS   # plants one bug and says whether the vectors notice
tools/twin.py run calculator          # the calculator, compiled as plain Rust
```

`AGENTS.md` has the layout and the rules for working here.

## License

MIT, as the C++ library is. The skills under `.claude/skills/` are Anthropic's, under Apache-2.0: see the `LICENSE` and `NOTICE` there.
