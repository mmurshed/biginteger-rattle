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
//! :time on|off        print how long each expression took
//! :load NAME PATH     read a value in decimal from a file
//! :save NAME PATH     write a value in decimal to a file
//! ```
//!
//! A line that ends with a backslash goes on in the next.
//!
//! NOT YET COMPILED: no Rattle compiler has run on this file.

use bigint::BigInt;
use expression::{evaluate, Variables};
use std::fs;
use std::io::stdin;
use std::time::Instant;

#[derive(Clone, Copy, PartialEq)]
enum Base {
    Decimal,
    Hexadecimal,
    Binary,
}

struct Settings {
    base: Base,
    digits: usize,
    time: bool,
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
  \\ at the end         go on in the next line
Directives:
  :help  :quit  :vars  :reset
  :base dec|hex|bin    how values are printed
  :digits N            print at most N digits, and all of them for 0
  :time on|off         print how long each expression took
  :load NAME PATH      read a value in decimal from a file
  :save NAME PATH      write a value in decimal to a file";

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
        (":time", 2) => match words[1] {
            "on" => settings.time = true,
            "off" => settings.time = false,
            _ => println!("error: the time is on or off"),
        },
        (":load", 3) if !is_name(words[1]) => println!("error: {} is not a name", words[1]),
        (":load", 3) => match fs::read_to_string(words[2]) {
            Ok(text) => match BigInt::parse_decimal(text.trim()) {
                Some(value) => {
                    println!("{} loaded ({} limbs)", words[1], value.limbs().len());
                    variables.set(words[1], value);
                }
                None => println!("error: {} does not hold a decimal number", words[2]),
            },
            Err(_) => println!("error: cannot read {}", words[2]),
        },
        (":save", 3) => match variables.get(words[1]) {
            Some(value) => match fs::write(words[2], value.to_decimal()) {
                Ok(()) => println!("wrote {}", words[2]),
                Err(_) => println!("error: cannot write {}", words[2]),
            },
            None => println!("error: unknown name {}", words[1]),
        },
        _ => println!("error: unknown directive, see :help"),
    }
    true
}

fn is_name(text: &str) -> bool {
    let mut bytes = text.bytes();
    match bytes.next() {
        Some(first) if first.is_ascii_alphabetic() || first == b'_' => {
            bytes.all(|byte| byte.is_ascii_alphanumeric() || byte == b'_')
        }
        _ => false,
    }
}

/// The name and the expression of `name = expression`, if the line is one.
fn assignment(line: &str) -> Option<(&str, &str)> {
    let place = line.find('=')?;
    let name = line[..place].trim();
    if is_name(name) { Some((name, &line[place + 1..])) } else { None }
}

fn main() {
    let mut variables = Variables::new();
    let mut settings = Settings { base: Base::Decimal, digits: 0, time: false };
    let mut begun = String::new();
    for line in stdin().lines() {
        let line = line.unwrap();
        if let Some(part) = line.trim_end().strip_suffix('\\') {
            begun.push_str(part);
            continue;
        }
        begun.push_str(&line);
        let whole = begun.clone();
        begun.clear();
        let line = whole.trim();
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
        let start = Instant::now();
        let result = evaluate(text, &variables);
        let took = start.elapsed();
        match result {
            Ok(value) => {
                println!("{}", shown(&value, &settings));
                if settings.time {
                    println!("({} us)", took.as_nanos() / 1000);
                }
                if let Some(name) = name {
                    variables.set(name, value.clone());
                }
                variables.set("ans", value);
            }
            Err(error) => println!("error: {} at column {}", error.message, error.position + 1),
        }
    }
}
