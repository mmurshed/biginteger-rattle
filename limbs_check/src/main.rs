//! Runs the limb kernels over the C++ library's test vectors.
//!
//! Reads the lines that `oracle/vectors` prints from standard input, and exits with 1 if a kernel
//! disagrees with one. `add` runs `add_n`, `sub` runs `sub_n`, `mul` runs `mul_1` and `addmul_1` as a
//! schoolbook product, and `div` runs `submul_1` to take quotient · divisor from the dividend.
//!
//! NOT YET COMPILED: no Rattle compiler has run on this file.

use limbs::{add_n, addmul_1, mul_1, sub_n, submul_1};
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
    trim(&mut limbs);
    limbs
}

fn trim(limbs: &mut Vec<u64>) {
    while limbs.last() == Some(&0) {
        limbs.pop();
    }
}

fn padded(limbs: &[u64], length: usize) -> Vec<u64> {
    let mut wide = limbs.to_vec();
    wide.resize(length, 0);
    wide
}

fn add(a: &[u64], b: &[u64]) -> Vec<u64> {
    let length = a.len().max(b.len());
    let mut r = vec![0; length];
    let carry = add_n(&mut r, &padded(a, length), &padded(b, length));
    r.push(carry);
    trim(&mut r);
    r
}

/// `a - b`, where `a` is at least `b`.
fn sub(a: &[u64], b: &[u64]) -> Vec<u64> {
    let mut r = vec![0; a.len()];
    let borrow = sub_n(&mut r, a, &padded(b, a.len()));
    assert!(borrow == 0);
    trim(&mut r);
    r
}

fn mul(a: &[u64], b: &[u64]) -> Vec<u64> {
    if b.is_empty() {
        return Vec::new();
    }
    let mut r = vec![0; a.len() + b.len()];
    let carry = mul_1(&mut r[..a.len()], a, b[0]);
    r[a.len()] = carry;
    for j in 1..b.len() {
        let carry = addmul_1(&mut r[j..j + a.len()], a, b[j]);
        r[j + a.len()] = carry;
    }
    trim(&mut r);
    r
}

/// `a - q · b`, where that is not negative.
fn remainder(a: &[u64], q: &[u64], b: &[u64]) -> Vec<u64> {
    let mut r = padded(a, a.len().max(q.len() + b.len()) + 1);
    for j in 0..q.len() {
        let mut borrow = submul_1(&mut r[j..j + b.len()], b, q[j]);
        let mut at = j + b.len();
        while borrow != 0 {
            let (limb, under) = r[at].overflowing_sub(borrow);
            r[at] = limb;
            borrow = under as u64;
            at += 1;
        }
    }
    trim(&mut r);
    r
}

fn main() {
    let (mut lines, mut wrong) = (0u64, 0u64);
    for line in stdin().lines() {
        let line = line.unwrap();
        let words: Vec<&str> = line.split_whitespace().collect();
        if words.is_empty() {
            continue;
        }
        let numbers: Vec<Vec<u64>> = words[1..].iter().map(|word| parse(word)).collect();
        let right = match (words[0], numbers.len()) {
            ("add", 3) => add(&numbers[0], &numbers[1]) == numbers[2],
            ("sub", 3) => sub(&numbers[0], &numbers[1]) == numbers[2],
            ("mul", 3) => mul(&numbers[0], &numbers[1]) == numbers[2],
            ("div", 4) => remainder(&numbers[0], &numbers[2], &numbers[1]) == numbers[3],
            _ => false,
        };
        lines += 1;
        if !right {
            wrong += 1;
            eprintln!("line {lines} is wrong: {}", words[0]);
        }
    }
    println!("{lines} lines, {wrong} wrong");
    if wrong != 0 || lines == 0 {
        exit(1);
    }
}
