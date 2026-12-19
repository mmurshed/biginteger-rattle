//! The lines of decimals and of expressions.

use crate::signed::number;
use crate::Tally;
use bigdecimal::{BigDecimal, RoundingMode};
use expression::{evaluate, Variables};
use std::cmp::Ordering;

fn decimal(tally: &mut Tally, unscaled: &str, scale: &str) -> BigDecimal {
    BigDecimal::new(number(tally, unscaled), scale.parse().unwrap())
}

fn mode(word: &str) -> RoundingMode {
    match word {
        "0" => RoundingMode::Up,
        "1" => RoundingMode::Down,
        "2" => RoundingMode::Ceiling,
        "3" => RoundingMode::Floor,
        "4" => RoundingMode::HalfUp,
        "5" => RoundingMode::HalfDown,
        "6" => RoundingMode::HalfEven,
        _ => panic!("not a way to round"),
    }
}

/// Checks one line. Returns whether its first word is one of this file's.
pub fn line(tally: &mut Tally, words: &[&str]) -> bool {
    match (words[0], words.len()) {
        ("dstr", 4) => {
            let a = decimal(tally, words[1], words[2]);
            tally.that("to_plain_string", a.to_plain_string() == words[3]);
        }
        ("dparse", 4) => {
            let a = decimal(tally, words[2], words[3]);
            tally.that("parse", BigDecimal::parse(words[1]).as_ref() == Some(&a));
        }
        ("dadd", 7) | ("dsub", 7) | ("dmul", 7) => {
            let (a, b) = (decimal(tally, words[1], words[2]), decimal(tally, words[3], words[4]));
            let r = decimal(tally, words[5], words[6]);
            match words[0] {
                "dadd" => tally.that("decimal add", a.add(&b) == r),
                "dsub" => tally.that("decimal sub", a.sub(&b) == r),
                _ => tally.that("decimal mul", a.mul(&b) == r),
            }
        }
        ("ddiv", 8) => {
            let (a, b) = (decimal(tally, words[1], words[2]), decimal(tally, words[3], words[4]));
            let r = decimal(tally, words[7], words[5]);
            tally.that("decimal divide", a.divide(&b, words[5].parse().unwrap(), mode(words[6])) == r);
        }
        ("dscale", 6) => {
            let a = decimal(tally, words[1], words[2]);
            let r = decimal(tally, words[5], words[3]);
            tally.that("set_scale", a.set_scale(words[3].parse().unwrap(), mode(words[4])) == r);
        }
        ("dstrip", 5) => {
            let (a, r) = (decimal(tally, words[1], words[2]), decimal(tally, words[3], words[4]));
            tally.that("strip_trailing_zeros", a.strip_trailing_zeros() == r);
        }
        ("dcmp", 6) => {
            let (a, b) = (decimal(tally, words[1], words[2]), decimal(tally, words[3], words[4]));
            let order = match words[5] {
                "-1" => Ordering::Less,
                "0" => Ordering::Equal,
                _ => Ordering::Greater,
            };
            tally.that("decimal compare", a.compare(&b) == order);
            tally.that("value_equals", a.value_equals(&b) == (order == Ordering::Equal));
        }
        ("eval", _) if words.len() >= 2 => {
            let got = evaluate(&words[2..].join(" "), &Variables::new());
            if words[1] == "error" {
                tally.that("evaluate, where there is no value", got.is_err());
            } else {
                let want = number(tally, words[1]);
                tally.that("evaluate", got.ok() == Some(want));
            }
        }
        _ => return false,
    }
    true
}
