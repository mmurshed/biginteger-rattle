# biginteger-rattle

The [BigMath](https://github.com/mmurshed/biginteger) C++ big-integer library, ported to [Rattle](https://github.com/anthropics/rattle) and proved against one specification in AnTT.

## Status

- **Proved:** `limbs`, `mul` and `div`, threaded products included. `bazel build //limbs //mul //div` passes on x86-64 Linux, and fails with planted bugs. The seven `asm fn` kernels in `limbs` are proved too.
- **Written and tested, not proved:** `bigint`, `numtheory`, `bigdecimal`, `expression`, `calculator`. Their first files say `NOT YET CHECKED` or `NOT YET COMPILED`.
- **Tested:** every crate agrees with the C++ library's test vectors, which Python's integers confirm: 193,269 checks, 0 wrong.

`bigspec/specs/Claims.antt` says what each routine promises.

## Speed

Rattle's code built without proofs, against the C++ library and GNU MP on an AMD EPYC 9B14. Below 1 is faster. Full tables are in [BENCHMARK.md](BENCHMARK.md).

| | Rattle / C++ | Rattle / GMP |
|---|---:|---:|
| `mul`, threads | 0.42 | 0.51 |
| `div` | 0.90 | 1.27 |
| `gcd` | 0.79 | 2.54 |

## Crates

| Crate | Contents |
|---|---|
| `bigspec` | The specification: what limbs mean and what each routine claims |
| `limbs` | Limb kernels: sums, differences, products by a limb, shifts, schoolbook |
| `pool` | Kept worker threads |
| `mul` | Karatsuba, Toom-3, and number-theoretic transforms, threaded |
| `div` | Algorithm D, divide and conquer, Newton, exact division |
| `bigint` | The signed integer, its operators and text |
| `numtheory` | Modular powers, primes, GCDs, roots, factorials, CRT |
| `bigdecimal`, `expression`, `calculator` | Decimals, the expression evaluator, the REPL |

## Running

```
git submodule update --init
tools/toolchain.sh      # Rattle, AnTT and Rust under .toolchain/
tools/test.sh           # specification, vectors and every crate as plain Rust
tools/bench.py          # times against the C++ library and GNU MP
bazel build //limbs //mul //div   # the proofs: x86-64 Linux, more than 8 GB of memory
```

The Rattle compiler runs only on x86-64 Linux. [AGENTS.md](AGENTS.md) has the layout and the rules for working here.

## Differences from the C++ library

x86-64 only, with 64-bit limbs. Threads serve products alone. No Toom-4 or higher, Fermat transform, or `long double`. Errors panic, except decimal parsing, rational reconstruction and conversions from floats, which return `None`.

## License

MIT, as the C++ library is. The skills under `.claude/skills/` are Anthropic's, under Apache-2.0: see the `LICENSE` and `NOTICE` there.
