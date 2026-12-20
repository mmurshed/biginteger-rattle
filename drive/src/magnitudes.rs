//! The lines without signs: the kernels and every algorithm for products and quotients.

use crate::{padded, Tally};
use limbs::{
    add_assign, add_n, addmul_1, mul_1, mul_basecase, sqr_basecase, sub_assign, sub_n, submul_1,
};
use mul::Algorithm;

pub fn add(tally: &mut Tally, a: &[u64], b: &[u64], want: &[u64]) {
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
pub fn sub(tally: &mut Tally, a: &[u64], b: &[u64], want: &[u64]) {
    let mut r = vec![0; a.len()];
    let borrow = sub_n(&mut r, a, &padded(b, a.len()));
    r.push(borrow);
    tally.check("sub_n", r, want);

    let mut r = a.to_vec();
    let borrow = sub_assign(&mut r, b);
    r.push(borrow);
    tally.check("sub_assign", r, want);
}

pub fn mul(tally: &mut Tally, a: &[u64], b: &[u64], want: &[u64]) {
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
    tally.check("transform on vectors", mul::mul_by(Algorithm::Lanes, a, b), want);
    // The same with its shortcuts taken from the shortest lengths, and on one thread.
    for (truncated, matrix, threads) in [(4, 0, 1), (0, 16, 1), (4, 16, 1), (4, 0, 0), (0, 0, 7), (64, 0, 2)] {
        mul::set_transform_lengths(truncated, matrix, if threads == 1 { 0 } else { 2 });
        mul::set_threads(threads);
        tally.check("transform, with its shortcuts", mul::mul_by(Algorithm::Ntt, a, b), want);
        tally.check("transform on vectors, with threads", mul::mul_by(Algorithm::Lanes, a, b), want);
    }
    mul::set_transform_lengths(0, 0, 0);
    mul::set_threads(0);
    tally.check("mul", mul::mul(a, b), want);
    tally.check("mul, turned", mul::mul(b, a), want);
}

pub fn sqr(tally: &mut Tally, a: &[u64], want: &[u64]) {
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
    tally.check("square by the transform on vectors", mul::sqr_by(Algorithm::Lanes, a), want);
    for (truncated, matrix, threads) in [(4, 0, 1), (0, 16, 1), (4, 16, 1), (4, 0, 0), (0, 0, 7)] {
        mul::set_transform_lengths(truncated, matrix, if threads == 1 { 0 } else { 2 });
        mul::set_threads(threads);
        tally.check("transform's square, with its shortcuts", mul::sqr_by(Algorithm::Ntt, a), want);
        tally.check("square by the transform on vectors, with threads", mul::sqr_by(Algorithm::Lanes, a), want);
    }
    mul::set_transform_lengths(0, 0, 0);
    mul::set_threads(0);
    tally.check("sqr", mul::sqr(a), want);
}

/// `a - q · b` by `submul_1`, where that is not negative.
pub fn div(tally: &mut Tally, a: &[u64], b: &[u64], q: &[u64], r: &[u64]) {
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
