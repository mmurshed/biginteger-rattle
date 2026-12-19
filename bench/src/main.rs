//! Times the library's operations for `tools/bench.py`.
//!
//!     bench THREADS MILLISECONDS
//!
//! THREADS is 1, or 0 for as many as the machine has. Each line of standard input is an operation and
//! two sizes, and gives a line with those, the nanoseconds that one call took, and a checksum of its
//! result. `oracle/bench.cpp` does the same for the other two libraries with the same operands, so
//! equal checksums mean equal results. Keep the two files in step.
//!
//! NOT YET COMPILED: no Rattle compiler has run on this file.

use bigint::BigInt;
use std::hint::black_box;
use std::io::stdin;
use std::time::Instant;

/// SplitMix64.
struct Random {
    state: u64,
}

impl Random {
    fn next(&mut self) -> u64 {
        self.state = self.state.wrapping_add(0x9e3779b97f4a7c15);
        let mut z = self.state;
        z = (z ^ (z >> 30)).wrapping_mul(0xbf58476d1ce4e5b9);
        z = (z ^ (z >> 27)).wrapping_mul(0x94d049bb133111eb);
        z ^ (z >> 31)
    }

    /// A number of this many random limbs, the top one not zero.
    fn number(&mut self, limbs: usize) -> BigInt {
        let mut list: Vec<u64> = Vec::with_capacity(limbs);
        for _ in 0..limbs {
            list.push(self.next());
        }
        list[limbs - 1] |= 1;
        BigInt::from_limbs(false, list)
    }
}

/// FNV's hash, a limb at a time.
fn hash_limbs(value: &BigInt) -> u64 {
    let mut hash = 0xcbf29ce484222325u64;
    for &limb in value.limbs() {
        hash = (hash ^ limb).wrapping_mul(0x100000001b3);
    }
    hash
}

fn hash_text(text: &str) -> u64 {
    let mut hash = 0xcbf29ce484222325u64;
    for &byte in text.as_bytes() {
        hash = (hash ^ byte as u64).wrapping_mul(0x100000001b3);
    }
    hash
}

/// The nanoseconds that one call takes, as the mean over a run of at least this many milliseconds.
fn time<T, F: Fn() -> T>(milliseconds: u64, work: F) -> f64 {
    let least = milliseconds * 1_000_000;
    let mut count = 1u64;
    loop {
        let start = Instant::now();
        for _ in 0..count {
            black_box(work());
        }
        let took = start.elapsed().as_nanos() as u64;
        if took >= least {
            return took as f64 / count as f64;
        }
        // Enough calls for a little more than the time asked, and at most a hundred times as many.
        let wanted = (least as f64 * 1.2 / (took.max(1) as f64) * count as f64) as u64;
        count = wanted.clamp(count + 1, count * 100);
    }
}

/// One operation: its time, and the checksum of its result.
fn run(operation: &str, n: usize, m: usize, ms: u64) -> Option<(f64, u64)> {
    let mut random = Random { state: 0x6269676d617468 ^ ((n as u64) << 32) ^ m as u64 };
    let bb = black_box::<&BigInt>;
    Some(match operation {
        "add" | "sub" | "mul" | "div" | "gcd" | "xgcd" => {
            let (a, b) = (random.number(n), random.number(m));
            match operation {
                "add" => (time(ms, || bb(&a).add(bb(&b))), hash_limbs(&a.add(&b))),
                "sub" => (time(ms, || bb(&a).sub(bb(&b))), hash_limbs(&a.sub(&b))),
                "mul" => (time(ms, || bb(&a).mul(bb(&b))), hash_limbs(&a.mul(&b))),
                "div" => {
                    let (q, r) = a.divrem(&b);
                    (time(ms, || bb(&a).divrem(bb(&b))), hash_limbs(&q) ^ hash_limbs(&r).rotate_left(1))
                }
                "gcd" => {
                    // A common factor of a quarter of the length.
                    let c = random.number((m / 4).max(1));
                    let (a, b) = (a.mul(&c), b.mul(&c));
                    (time(ms, || numtheory::gcd(bb(&a), bb(&b))), hash_limbs(&numtheory::gcd(&a, &b)))
                }
                _ => (time(ms, || numtheory::extended_gcd(bb(&a), bb(&b))), hash_limbs(&numtheory::extended_gcd(&a, &b).gcd)),
            }
        }
        "sqr" => {
            let a = random.number(n);
            (time(ms, || bb(&a).sqr()), hash_limbs(&a.sqr()))
        }
        "divexact" => {
            let b = random.number(m);
            let a = random.number(n - m).mul(&b);
            (time(ms, || bb(&a).div_exact(bb(&b))), hash_limbs(&a.div_exact(&b)))
        }
        "powmod" => {
            let (base, exponent) = (random.number(n), random.number(m));
            let modulus = random.number(n).shl(1).add_u64(1);
            let r = numtheory::pow_mod(&base, &exponent, &modulus);
            (time(ms, || numtheory::pow_mod(bb(&base), bb(&exponent), bb(&modulus))), hash_limbs(&r))
        }
        "sqrt" => {
            let a = random.number(n);
            (time(ms, || numtheory::sqrt_rem(bb(&a))), hash_limbs(&numtheory::sqrt_rem(&a).1))
        }
        "print" => {
            let a = random.number(n);
            (time(ms, || bb(&a).to_decimal()), hash_text(&a.to_decimal()))
        }
        "parse" => {
            let a = random.number(n);
            let text = a.to_decimal();
            let parsed = BigInt::parse_decimal(&text).unwrap();
            (time(ms, || BigInt::parse_decimal(black_box(text.as_str()))), hash_limbs(&parsed))
        }
        "factorial" => (time(ms, || numtheory::factorial(black_box(n as u64))), hash_limbs(&numtheory::factorial(n as u64))),
        "binomial" => {
            let (n, m) = (n as u64, m as u64);
            (time(ms, || numtheory::binomial(black_box(n), black_box(m))), hash_limbs(&numtheory::binomial(n, m)))
        }
        _ => return None,
    })
}

fn main() {
    let arguments: Vec<String> = std::env::args().collect();
    let threads: usize = arguments[1].parse().unwrap();
    let milliseconds: u64 = arguments[2].parse().unwrap();
    mul::set_threads(threads);
    for line in stdin().lines() {
        let line = line.unwrap();
        let words: Vec<&str> = line.split_whitespace().collect();
        let (n, m) = (words[1].parse().unwrap(), words[2].parse().unwrap());
        match run(words[0], n, m, milliseconds) {
            Some((nanoseconds, hash)) => println!("{} {n} {m} {nanoseconds:.2} {hash:x}", words[0]),
            None => panic!("unknown operation {}", words[0]),
        }
    }
}
