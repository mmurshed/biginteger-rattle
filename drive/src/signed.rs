//! The lines with signs: arithmetic, comparison, shifts, powers and text.

use crate::{padded, parse, Tally};
use bigint::BigInt;
use std::cmp::Ordering;

/// A number in hexadecimal with `-` before a negative one, read by this file and not by the library,
/// which is then checked against it.
pub fn number(tally: &mut Tally, word: &str) -> BigInt {
    let (negative, digits) = match word.strip_prefix('-') {
        Some(digits) => (true, digits),
        None => (false, word),
    };
    let value = BigInt::from_limbs(negative, parse(digits));
    tally.that("parse_hex", BigInt::parse_hex(word).as_ref() == Some(&value));
    tally.that("to_hex", value.to_hex() == word);
    tally.that("from_slice", BigInt::from_slice(negative, &padded(value.limbs(), value.limbs().len() + 2)) == value);
    // The bytes that the digits spell, two digits to a byte from the low end.
    let even = if digits.len() % 2 == 1 { format!("0{digits}") } else { digits.to_string() };
    let mut bytes: Vec<u8> = (0..even.len() / 2).map(|i| u8::from_str_radix(&even[2 * i..2 * i + 2], 16).unwrap()).collect();
    tally.that("from_bytes_be", BigInt::from_bytes_be(negative, &bytes) == value);
    tally.that("to_bytes_be", value.is_zero() || value.to_bytes_be() == bytes);
    bytes.reverse();
    bytes.push(0);
    tally.that("from_bytes_le", BigInt::from_bytes_le(negative, &bytes) == value);
    bytes.pop();
    tally.that("to_bytes_le", if value.is_zero() { value.to_bytes_le().is_empty() } else { value.to_bytes_le() == bytes });
    value
}

/// Checks one line. Returns whether its first word is one of this file's.
pub fn line(tally: &mut Tally, words: &[&str]) -> bool {
    match (words[0], words.len()) {
        ("sadd", 4) => {
            let (a, b, r) = (number(tally, words[1]), number(tally, words[2]), number(tally, words[3]));
            tally.that("add", a.add(&b) == r);
            tally.that("the operators + and -", &a + &b == r && &r - &a == b && &(-&a) + &r == b);
            tally.that("add, turned", b.add(&a) == r);
            tally.that("sub from the sum", r.sub(&b) == a);
        }
        ("ssub", 4) => {
            let (a, b, r) = (number(tally, words[1]), number(tally, words[2]), number(tally, words[3]));
            tally.that("sub", a.sub(&b) == r);
            tally.that("sub, turned", b.sub(&a) == r.negated());
        }
        ("smul", 4) => {
            let (a, b, r) = (number(tally, words[1]), number(tally, words[2]), number(tally, words[3]));
            tally.that("mul", a.mul(&b) == r);
            tally.that("the operator *", &a * &b == r);
            if !b.is_zero() {
                tally.that("div_exact of the product", r.div_exact(&b) == a);
            }
            if a.limbs() == b.limbs() {
                tally.that("sqr", a.sqr() == r.abs());
            }
            tally.that("mul, turned", b.mul(&a) == r);
            if b.limbs().len() == 1 {
                let product = a.mul_u64(b.limbs()[0]);
                tally.that("mul_u64", if b.is_negative() { product.negated() == r } else { product == r });
            }
        }
        ("sdiv", 5) => {
            let (a, b) = (number(tally, words[1]), number(tally, words[2]));
            let (q, r) = (number(tally, words[3]), number(tally, words[4]));
            let (quotient, remainder) = a.divrem(&b);
            tally.that("divrem's quotient", quotient == q);
            tally.that("divrem's remainder", remainder == r);
            tally.that("div", a.div(&b) == q);
            tally.that("the operators / and %", &a / &b == q && &a % &b == r);
            // One divisor kept for three dividends of different lengths.
            let kept = b.cache_division();
            let (quotient, remainder) = kept.divrem(&a);
            tally.that("a kept divisor", quotient == q && remainder == r);
            let (quotient, remainder) = kept.divrem(&r);
            tally.that("a kept divisor, of a remainder", quotient.is_zero() && remainder == r);
            let longer = a.shl(64 * (1 + b.limbs().len() as u64)).add(&a);
            tally.that("a kept divisor, of a longer dividend", kept.div(&longer) == longer.div(&b));
            tally.that("rem", a.rem(&b) == r);
            let modulo = a.modulo(&b);
            let expected = if r.is_negative() { r.add(&b.abs()) } else { r.clone() };
            tally.that("modulo", modulo == expected && !modulo.is_negative());
            if b.limbs().len() == 1 {
                let (quotient, remainder) = a.divrem_u64(b.limbs()[0]);
                let quotient = if b.is_negative() { quotient.negated() } else { quotient };
                tally.that("divrem_u64", quotient == q && BigInt::from_u64(remainder) == r.abs());
            }
        }
        ("cmp", 4) => {
            let (a, b) = (number(tally, words[1]), number(tally, words[2]));
            let order = match words[3] {
                "-1" => Ordering::Less,
                "0" => Ordering::Equal,
                "1" => Ordering::Greater,
                _ => return false,
            };
            tally.that("compare", a.compare(&b) == order);
            tally.that("compare, turned", b.compare(&a) == order.reverse());
            tally.that("equality", (a == b) == (order == Ordering::Equal));
            tally.that("sign", a.sign() == a.compare(&BigInt::zero()) as i32);
        }
        ("shl", 4) | ("shr", 4) => {
            let (a, r) = (number(tally, words[1]), number(tally, words[3]));
            let count: u64 = words[2].parse().unwrap();
            if words[0] == "shl" {
                tally.that("shl", a.shl(count) == r);
                tally.that("the operators << and >>", &a << count == r && &r >> count == a);
                tally.that("shr of the shifted", r.shr(count) == a);
                tally.that("bit_len", a.is_zero() || r.bit_len() == a.bit_len() + count);
                tally.that("trailing_zeros", a.is_zero() || r.trailing_zeros() == a.trailing_zeros() + count);
            } else {
                tally.that("shr", a.shr(count) == r);
                tally.that("bit", a.bit(count) == !r.is_even());
            }
        }
        ("pow", 4) => {
            let (a, r) = (number(tally, words[1]), number(tally, words[3]));
            let exponent: u64 = words[2].parse().unwrap();
            tally.that("pow", a.pow(exponent) == r);
        }
        ("dec", 3) => {
            let a = number(tally, words[1]);
            tally.that("to_decimal", a.to_decimal() == words[2]);
            tally.that("Display", format!("{a}") == words[2]);
            tally.that("FromStr", words[2].parse::<BigInt>().ok() == Some(a.clone()));
            tally.that("parse_decimal", BigInt::parse_decimal(words[2]).as_ref() == Some(&a));
        }
        ("divx", 4) => {
            let (a, b, q) = (number(tally, words[1]), number(tally, words[2]), number(tally, words[3]));
            tally.that("div_exact", a.div_exact(&b) == q);
            tally.that("div, where the divisor divides", a.div(&b) == q);
        }
        ("f64", 3) => {
            let value = f64::from_bits(u64::from_str_radix(words[1], 16).unwrap());
            let r = number(tally, words[2]);
            tally.that("from_f64", BigInt::from_f64(value) == Some(r));
            tally.that("from_f64 of what is not a number", BigInt::from_f64(f64::NAN).is_none() && BigInt::from_f64(f64::INFINITY).is_none());
        }
        ("f80", 4) => {
            let sign_exponent = u16::from_str_radix(words[1], 16).unwrap();
            let mantissa = u64::from_str_radix(words[2], 16).unwrap();
            let r = if words[3] == "none" { None } else { Some(number(tally, words[3])) };
            tally.that("from_f80_bits", BigInt::from_f80_bits(sign_exponent, mantissa) == r);
        }
        ("f128", 3) => {
            let bits = u128::from_str_radix(words[1], 16).unwrap();
            let r = if words[2] == "none" { None } else { Some(number(tally, words[2])) };
            tally.that("from_f128_bits", BigInt::from_f128_bits(bits) == r);
        }
        _ => return false,
    }
    true
}
