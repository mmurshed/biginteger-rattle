//! A calculator over whole numbers of any size.
//!
//! Reads a line at a time from standard input. A line is an expression, whose value is printed and
//! kept as `ans`; or `name = expression`, which also keeps the value under the name; or a directive:
//!
//! ```text
//! :help               this text
//! :quit               stop
//! :vars               the names that are set, with their values
//! :reset              forget every name
//! :base dec|hex|bin   how values are printed
//! :digits N           print at most N digits of a value, and all of them for 0
//! ```
//!
//! NOT YET COMPILED: no Rattle compiler has run on this file.

use bigint::BigInt;
use expression::{evaluate, Variables};
use std::io::stdin;

#[derive(Clone, Copy, PartialEq)]
enum Base {
    Decimal,
    Hexadecimal,
    Binary,
}

struct Settings {
    base: Base,
    digits: usize,
}

fn binary(value: &BigInt) -> String {
    if value.is_zero() {
        return String::from("0");
    }
    let mut text = String::new();
    if value.is_negative() {
        text.push('-');
    }
    let mut place = value.bit_len();
    while place > 0 {
        place -= 1;
        text.push(if value.bit(place) { '1' } else { '0' });
    }
    text
}

/// A value as text in the base that is set, cut to the digits that are set.
fn shown(value: &BigInt, settings: &Settings) -> String {
    let (prefix, text) = match settings.base {
        Base::Decimal => ("", value.to_decimal()),
        Base::Hexadecimal => ("0x", value.to_hex()),
        Base::Binary => ("0b", binary(value)),
    };
    let (sign, digits) = match text.strip_prefix('-') {
        Some(digits) => ("-", digits),
        None => ("", text.as_str()),
    };
    if settings.digits == 0 || digits.len() <= settings.digits {
        return format!("{sign}{prefix}{digits}");
    }
    let more = digits.len() - settings.digits;
    format!("{sign}{prefix}{}...({more} more)", &digits[..settings.digits])
}

const HELP: &str = "Expressions:
  + - * / %            arithmetic on whole numbers; / rounds toward zero
  ^                    power, which takes what is on its right first
  ( )                  grouping
  123_456  0xff  0b101 numbers, with _ allowed between digits
  ans                  the last value
  name = expression    keep a value under a name
  # comment            to the end of the line
Directives:
  :help  :quit  :vars  :reset
  :base dec|hex|bin    how values are printed
  :digits N            print at most N digits, and all of them for 0";

/// Carries out a directive. Returns whether to go on.
fn directive(line: &str, variables: &mut Variables, settings: &mut Settings) -> bool {
    let words: Vec<&str> = line.split_whitespace().collect();
    match (words[0], words.len()) {
        (":quit", 1) | (":q", 1) => return false,
        (":help", 1) => println!("{HELP}"),
        (":reset", 1) => variables.clear(),
        (":vars", 1) => {
            if variables.len() == 0 {
                println!("(no variables)");
            }
            let mut i = 0;
            while i < variables.len() {
                let (name, value) = variables.at(i);
                println!("{name} = {}", shown(value, settings));
                i += 1;
            }
        }
        (":base", 2) => match words[1] {
            "dec" => settings.base = Base::Decimal,
            "hex" => settings.base = Base::Hexadecimal,
            "bin" => settings.base = Base::Binary,
            _ => println!("error: the base is dec, hex or bin"),
        },
        (":digits", 2) => match words[1].parse::<usize>() {
            Ok(digits) => settings.digits = digits,
            Err(_) => println!("error: the digits are a whole number"),
        },
        _ => println!("error: unknown directive, see :help"),
    }
    true
}

/// The name and the expression of `name = expression`, if the line is one.
fn assignment(line: &str) -> Option<(&str, &str)> {
    let place = line.find('=')?;
    let name = line[..place].trim();
    let mut bytes = name.bytes();
    let first = bytes.next()?;
    let start = first.is_ascii_alphabetic() || first == b'_';
    if start && bytes.all(|byte| byte.is_ascii_alphanumeric() || byte == b'_') {
        Some((name, &line[place + 1..]))
    } else {
        None
    }
}

fn main() {
    let mut variables = Variables::new();
    let mut settings = Settings { base: Base::Decimal, digits: 0 };
    for line in stdin().lines() {
        let line = line.unwrap();
        let line = line.trim();
        if line.is_empty() || line.starts_with('#') {
            continue;
        }
        if line.starts_with(':') {
            if !directive(line, &mut variables, &mut settings) {
                break;
            }
            continue;
        }
        let (name, text) = match assignment(line) {
            Some((name, text)) => (Some(name), text),
            None => (None, line),
        };
        match evaluate(text, &variables) {
            Ok(value) => {
                println!("{}", shown(&value, &settings));
                if let Some(name) = name {
                    variables.set(name, value.clone());
                }
                variables.set("ans", value);
            }
            Err(error) => println!("error: {} at column {}", error.message, error.position + 1),
        }
    }
}
