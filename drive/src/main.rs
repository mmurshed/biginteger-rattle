//! Runs every routine over the C++ library's test vectors.
//!
//! Reads the lines that `oracle/vectors` prints from standard input, and exits with 1 if a routine
//! disagrees with one. Each line is checked by every routine that can compute it: the kernels, each
//! algorithm at its top level, and the entry that chooses among them.
//!
//! NOT YET COMPILED: no Rattle compiler has run on this file.

mod decimals;
mod magnitudes;
mod signed;
mod theory;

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
pub struct Tally {
    line: u64,
    checks: u64,
    wrong: u64,
}

impl Tally {
    pub fn that(&mut self, name: &str, right: bool) {
        self.checks += 1;
        if !right {
            self.wrong += 1;
            eprintln!("line {}: {name} is wrong", self.line);
        }
    }

    pub fn check(&mut self, name: &str, got: Vec<u64>, want: &[u64]) {
        self.that(name, trim(got) == want);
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
        let known = match words[0] {
            "add" | "sub" | "mul" | "sqr" | "div" => {
                let n: Vec<Vec<u64>> = words[1..].iter().map(|word| parse(word)).collect();
                match (words[0], n.len()) {
                    ("add", 3) => magnitudes::add(&mut tally, &n[0], &n[1], &n[2]),
                    ("sub", 3) => magnitudes::sub(&mut tally, &n[0], &n[1], &n[2]),
                    ("mul", 3) => magnitudes::mul(&mut tally, &n[0], &n[1], &n[2]),
                    ("sqr", 2) => magnitudes::sqr(&mut tally, &n[0], &n[1]),
                    ("div", 4) => magnitudes::div(&mut tally, &n[0], &n[1], &n[2], &n[3]),
                    _ => panic!("line {}: the wrong count of numbers", tally.line),
                }
                true
            }
            _ => {
                signed::line(&mut tally, &words)
                    || theory::line(&mut tally, &words)
                    || decimals::line(&mut tally, &words)
            }
        };
        if !known {
            tally.wrong += 1;
            eprintln!("line {}: not a line of vectors", tally.line);
        }
    }
    println!("{} lines, {} checks, {} wrong", tally.line, tally.checks, tally.wrong);
    if tally.wrong != 0 || tally.line == 0 {
        exit(1);
    }
}
