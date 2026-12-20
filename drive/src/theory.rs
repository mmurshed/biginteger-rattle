//! The lines of number theory.

use crate::signed::number;
use crate::Tally;
use bigint::BigInt;
use numtheory::ChineseRemainderPlan;

fn words_of(text: &str) -> Vec<u64> {
    text.split(',').map(|word| u64::from_str_radix(word, 16).unwrap()).collect()
}

/// Checks one line. Returns whether its first word is one of this file's.
pub fn line(tally: &mut Tally, words: &[&str]) -> bool {
    match (words[0], words.len()) {
        ("powmod", 5) => {
            let (base, exponent) = (number(tally, words[1]), number(tally, words[2]));
            let (modulus, r) = (number(tally, words[3]), number(tally, words[4]));
            tally.that("pow_mod", numtheory::pow_mod(&base, &exponent, &modulus) == r);
        }
        ("gcd", 4) => {
            let (a, b, g) = (number(tally, words[1]), number(tally, words[2]), number(tally, words[3]));
            tally.that("gcd", numtheory::gcd(&a, &b) == g);
            tally.that("gcd, turned", numtheory::gcd(&b, &a) == g);
            tally.that("the half-GCD from the shortest numbers", numtheory::gcd_with(&a, &b, 2, 2) == g);
            tally.that("the half-GCD from short numbers", numtheory::gcd_with(&a, &b, 6, 3) == g);
            tally.that("Lehmer's steps alone", numtheory::gcd_with(&a, &b, usize::MAX, 0) == g);
        }
        ("xgcd", 6) => {
            let (a, b, g) = (number(tally, words[1]), number(tally, words[2]), number(tally, words[3]));
            let (x, y) = (number(tally, words[4]), number(tally, words[5]));
            let result = numtheory::extended_gcd(&a, &b);
            tally.that("extended_gcd's divisor", result.gcd == g);
            tally.that("extended_gcd's identity", a.mul(&result.x).add(&b.mul(&result.y)) == g);
            tally.that("extended_gcd's coefficients", result.x == x && result.y == y);
            for (threshold, base) in [(2, 2), (6, 3), (usize::MAX, 0)] {
                let result = numtheory::extended_gcd_with(&a, &b, threshold, base);
                tally.that("extended_gcd at other lengths, the divisor", result.gcd == g);
                tally.that("extended_gcd at other lengths, the identity", a.mul(&result.x).add(&b.mul(&result.y)) == g);
            }
        }
        ("prime", 3) => {
            let n = number(tally, words[1]);
            tally.that("is_probable_prime", numtheory::is_probable_prime(&n, 32) == (words[2] == "1"));
        }
        ("nextprime", 3) => {
            let (n, p) = (number(tally, words[1]), number(tally, words[2]));
            tally.that("next_probable_prime", numtheory::next_probable_prime(&n, 32) == p);
        }
        ("sqrt", 4) => {
            let (n, root, rest) = (number(tally, words[1]), number(tally, words[2]), number(tally, words[3]));
            let (got_root, got_rest) = numtheory::sqrt_rem(&n);
            tally.that("sqrt_rem", got_root == root && got_rest == rest);
        }
        ("root", 5) => {
            let (n, root, rest) = (number(tally, words[1]), number(tally, words[3]), number(tally, words[4]));
            let degree: u64 = words[2].parse().unwrap();
            let (got_root, got_rest) = numtheory::root_rem(&n, degree);
            tally.that("root_rem", got_root == root && got_rest == rest);
        }
        ("fact", 3) => {
            let r = number(tally, words[2]);
            tally.that("factorial", numtheory::factorial(words[1].parse().unwrap()) == r);
        }
        ("binom", 4) => {
            let r = number(tally, words[3]);
            let (n, k): (u64, u64) = (words[1].parse().unwrap(), words[2].parse().unwrap());
            tally.that("binomial", numtheory::binomial(n, k) == r);
        }
        ("crt", 5) => {
            let plan = ChineseRemainderPlan::new(&words_of(words[1]));
            let (value, result) = (number(tally, words[2]), number(tally, words[4]));
            let residues = words_of(words[3]);
            tally.that("reduce", plan.reduce(&value) == residues);
            tally.that("reconstruct", plan.reconstruct(&residues) == result);
            tally.that("the plan's modulus", value.sub(&result).rem(plan.modulus()).is_zero());
        }
        ("crtx", 4) => {
            let plan = ChineseRemainderPlan::new(&words_of(words[1]));
            let result = number(tally, words[3]);
            tally.that("reconstruct", plan.reconstruct(&words_of(words[2])) == result);
        }
        ("ratrec", 6) | ("ratrec", 7) => {
            let (residue, modulus) = (number(tally, words[1]), number(tally, words[2]));
            let (n_bound, d_bound) = (number(tally, words[3]), number(tally, words[4]));
            let got = numtheory::reconstruct_rational(&residue, &modulus, &n_bound, &d_bound);
            let want: Option<(BigInt, BigInt)> =
                if words.len() == 7 { Some((number(tally, words[5]), number(tally, words[6]))) } else { None };
            tally.that("reconstruct_rational", got == want);
        }
        _ => return false,
    }
    true
}
