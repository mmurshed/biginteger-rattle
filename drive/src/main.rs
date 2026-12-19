//! Runs every routine over the C++ library's test vectors.
//!
//! Reads the lines that `oracle/vectors` prints from standard input, and exits with 1 if a routine
//! disagrees with one. Each line is checked by every routine that can compute it: the kernels, each
//! algorithm at its top level, and the entry that chooses among them.
//!
//! NOT YET COMPILED: no Rattle compiler has run on this file.

use limbs::{
    add_assign, add_n, addmul_1, mul_1, mul_basecase, sqr_basecase, sub_assign, sub_n, submul_1,
};
use mul::Algorithm;
use std::io::stdin;
use std::process::exit;

/// The limbs of a number in hexadecimal, the lowest first, with no zero limb on top.
fn parse(text: &str) -> Vec<u64> {
    let mut limbs = Vec::new();
    let mut limb = 0u64;
    let mut shift = 0u32;
    for &byte in text.as_bytes().iter().rev() {
        let digit = match byte {
            b'0'..=b'9' => byte - b'0',
            b'a'..=b'f' => byte - b'a' + 10,
            _ => panic!("not a hexadecimal digit"),
        };
        limb |= (digit as u64) << shift;
        shift += 4;
        if shift == 64 {
            limbs.push(limb);
            limb = 0;
            shift = 0;
        }
    }
    if shift > 0 {
        limbs.push(limb);
    }
    trim(limbs)
}

fn trim(mut limbs: Vec<u64>) -> Vec<u64> {
    while limbs.last() == Some(&0) {
        limbs.pop();
    }
    limbs
}

fn padded(limbs: &[u64], length: usize) -> Vec<u64> {
    let mut wide = limbs.to_vec();
    wide.resize(length, 0);
    wide
}

/// Counts what was checked, and names what was wrong.
struct Tally {
    line: u64,
    checks: u64,
    wrong: u64,
}

impl Tally {
    fn check(&mut self, name: &str, got: Vec<u64>, want: &[u64]) {
        self.checks += 1;
        if trim(got) != want {
            self.wrong += 1;
            eprintln!("line {}: {name} is wrong", self.line);
        }
    }
}

fn add(tally: &mut Tally, a: &[u64], b: &[u64], want: &[u64]) {
    let length = a.len().max(b.len());
    let mut r = vec![0; length];
    let carry = add_n(&mut r, &padded(a, length), &padded(b, length));
    r.push(carry);
    tally.check("add_n", r, want);

    let (long, short) = if a.len() >= b.len() { (a, b) } else { (b, a) };
    let mut r = long.to_vec();
    let carry = add_assign(&mut r, short);
    r.push(carry);
    tally.check("add_assign", r, want);
}

/// `a - b`, where `a` is at least `b`.
fn sub(tally: &mut Tally, a: &[u64], b: &[u64], want: &[u64]) {
    let mut r = vec![0; a.len()];
    let borrow = sub_n(&mut r, a, &padded(b, a.len()));
    r.push(borrow);
    tally.check("sub_n", r, want);

    let mut r = a.to_vec();
    let borrow = sub_assign(&mut r, b);
    r.push(borrow);
    tally.check("sub_assign", r, want);
}

fn mul(tally: &mut Tally, a: &[u64], b: &[u64], want: &[u64]) {
    // The rows of the schoolbook product, from the kernels.
    if !b.is_empty() && a.len() * b.len() <= 1 << 16 {
        let mut r = vec![0; a.len() + b.len()];
        let carry = mul_1(&mut r[..a.len()], a, b[0]);
        r[a.len()] = carry;
        for j in 1..b.len() {
            let carry = addmul_1(&mut r[j..j + a.len()], a, b[j]);
            r[j + a.len()] = carry;
        }
        tally.check("mul_1 and addmul_1", r, want);
    }
    if a.len() * b.len() <= 1 << 22 {
        let mut r = vec![0; a.len() + b.len()];
        mul_basecase(&mut r, a, b);
        tally.check("mul_basecase", r, want);
        let mut r = vec![0; a.len() + b.len()];
        mul_basecase(&mut r, b, a);
        tally.check("mul_basecase, turned", r, want);
    }
    let (long, short) = if a.len() >= b.len() { (a, b) } else { (b, a) };
    if short.len() >= 2 {
        tally.check("Karatsuba", mul::mul_by(Algorithm::Karatsuba, a, b), want);
    }
    if short.len() > 2 * ((long.len() + 2) / 3) {
        tally.check("Toom-3", mul::mul_by(Algorithm::Toom3, a, b), want);
    }
    tally.check("transform", mul::mul_by(Algorithm::Ntt, a, b), want);
    tally.check("mul", mul::mul(a, b), want);
    tally.check("mul, turned", mul::mul(b, a), want);
}

fn sqr(tally: &mut Tally, a: &[u64], want: &[u64]) {
    if a.len() <= 1 << 11 {
        let mut r = vec![0; 2 * a.len()];
        sqr_basecase(&mut r, a);
        tally.check("sqr_basecase", r, want);
    }
    if a.len() >= 3 {
        tally.check("Karatsuba's square", mul::sqr_by(Algorithm::Karatsuba, a), want);
        tally.check("Toom-3's square", mul::sqr_by(Algorithm::Toom3, a), want);
    }
    tally.check("transform's square", mul::sqr_by(Algorithm::Ntt, a), want);
    tally.check("sqr", mul::sqr(a), want);
}

/// `a - q · b` by `submul_1`, where that is not negative.
fn div(tally: &mut Tally, a: &[u64], b: &[u64], q: &[u64], r: &[u64]) {
    if q.len() * b.len() <= 1 << 16 {
        let mut left = padded(a, a.len().max(q.len() + b.len()) + 1);
        for j in 0..q.len() {
            let mut borrow = submul_1(&mut left[j..j + b.len()], b, q[j]);
            let mut at = j + b.len();
            while borrow != 0 {
                let (limb, under) = left[at].overflowing_sub(borrow);
                left[at] = limb;
                borrow = under as u64;
                at += 1;
            }
        }
        tally.check("submul_1", left, r);
    }
    if b.len() == 1 {
        let mut quotient = vec![0; a.len()];
        let remainder = div::divide_1(&mut quotient, a, b[0]);
        tally.check("divide_1", quotient, q);
        tally.check("divide_1's remainder", vec![remainder], r);
    }
    let algorithms = [
        ("schoolbook division", div::Algorithm::Schoolbook, a.len() * b.len() <= 1 << 22),
        ("recursive division", div::Algorithm::Recursive, true),
        ("Newton's division", div::Algorithm::Newton, true),
        ("divrem", div::Algorithm::Auto, true),
    ];
    for (name, algorithm, wanted) in algorithms {
        if wanted {
            let (quotient, remainder) = div::divrem_by(algorithm, a, b);
            tally.check(name, quotient, q);
            tally.check(name, remainder, r);
        }
    }
}

fn main() {
    let mut tally = Tally { line: 0, checks: 0, wrong: 0 };
    for line in stdin().lines() {
        let line = line.unwrap();
        let words: Vec<&str> = line.split_whitespace().collect();
        if words.is_empty() {
            continue;
        }
        tally.line += 1;
        let n: Vec<Vec<u64>> = words[1..].iter().map(|word| parse(word)).collect();
        match (words[0], n.len()) {
            ("add", 3) => add(&mut tally, &n[0], &n[1], &n[2]),
            ("sub", 3) => sub(&mut tally, &n[0], &n[1], &n[2]),
            ("mul", 3) => mul(&mut tally, &n[0], &n[1], &n[2]),
            ("sqr", 2) => sqr(&mut tally, &n[0], &n[1]),
            ("div", 4) => div(&mut tally, &n[0], &n[1], &n[2], &n[3]),
            _ => {
                tally.wrong += 1;
                eprintln!("line {}: not a line of vectors", tally.line);
            }
        }
    }
    println!("{} lines, {} checks, {} wrong", tally.line, tally.checks, tally.wrong);
    if tally.wrong != 0 || tally.line == 0 {
        exit(1);
    }
}
