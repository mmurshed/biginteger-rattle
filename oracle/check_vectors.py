#!/usr/bin/env python3
"""Checks test vectors against Python's own integers, which share no code with the C++ library.

Reads the lines that `vectors` prints, from standard input or the files named, and exits with 1 if any is wrong.
"""

import fileinput
import math
import struct
import sys
from fractions import Fraction

# The longest text here has far more digits than the limit Python sets for conversions by default.
sys.set_int_max_str_digits(0)


def truncated(a, b):
    """The quotient rounded toward zero, and the remainder, which has the sign of `a`."""
    quotient = abs(a) // abs(b)
    if (a < 0) != (b < 0):
        quotient = -quotient
    return quotient, a - quotient * b


def shifted(a, count):
    """The magnitude divided by a power of two and rounded down, with the sign of `a`."""
    return -(-a >> count) if a < 0 else a >> count


def prime(n):
    """Miller and Rabin's test to the first 40 primes as bases, which is exact far past 64 bits."""
    if n < 2:
        return False
    bases = [2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71, 73, 79, 83, 89, 97,
             101, 103, 107, 109, 113, 127, 131, 137, 139, 149, 151, 157, 163, 167, 173]
    for p in bases:
        if n % p == 0:
            return n == p
    odd, twos = n - 1, 0
    while odd % 2 == 0:
        odd //= 2
        twos += 1
    for base in bases:
        x = pow(base, odd, n)
        if x in (1, n - 1):
            continue
        for _ in range(twos - 1):
            x = x * x % n
            if x == n - 1:
                break
        else:
            return False
    return True


def root_is(n, degree, root, rest):
    """Whether `root` is the root of `n` rounded toward zero, and `rest` what is left."""
    if n < 0:
        return degree % 2 == 1 and root_is(-n, degree, -root, -rest)
    return root >= 0 and root**degree <= n < (root + 1) ** degree and rest == n - root**degree


def fraction(residue, modulus, n_bound, d_bound):
    """Wang's rational reconstruction: the one fraction within the bounds, or None."""
    left, right = modulus, residue % modulus
    left_coefficient, right_coefficient = 0, 1
    if right == 0:
        return 0, 1
    while right > n_bound:
        quotient = left // right
        left, right = right, left - quotient * right
        left_coefficient, right_coefficient = right_coefficient, left_coefficient - quotient * right_coefficient
    if right_coefficient < 0:
        right, right_coefficient = -right, -right_coefficient
    if right_coefficient == 0 or right_coefficient > d_bound or math.gcd(right, right_coefficient) != 1:
        return None
    return right, right_coefficient


def words_of(text):
    return [int(word, 16) for word in text.split(",")]


def theory(words):
    operation = words[0]
    if operation == "powmod":
        base, exponent, modulus, r = (int(word, 16) for word in words[1:])
        return modulus > 0 and exponent >= 0 and pow(base, exponent, modulus) == r
    if operation == "gcd":
        a, b, g = (int(word, 16) for word in words[1:])
        return math.gcd(a, b) == g
    if operation == "xgcd":
        a, b, g, x, y = (int(word, 16) for word in words[1:])
        return math.gcd(a, b) == g and a * x + b * y == g
    if operation == "prime":
        return prime(int(words[1], 16)) == (words[2] == "1") and words[2] in ("0", "1")
    if operation == "nextprime":
        n, p = int(words[1], 16), int(words[2], 16)
        return p > n and prime(p) and not any(prime(between) for between in range(max(n + 1, 2), p))
    if operation == "sqrt":
        n, root, rest = (int(word, 16) for word in words[1:])
        return n >= 0 and math.isqrt(n) == root and n - root * root == rest
    if operation == "root":
        n, degree, root, rest = int(words[1], 16), int(words[2]), int(words[3], 16), int(words[4], 16)
        return degree > 0 and root_is(n, degree, root, rest)
    if operation == "fact":
        return math.factorial(int(words[1])) == int(words[2], 16)
    if operation == "binom":
        return math.comb(int(words[1]), int(words[2])) == int(words[3], 16)
    if operation in ("crt", "crtx"):
        moduli, residues, result = words_of(words[1]), words_of(words[-2]), int(words[-1], 16)
        product = math.prod(moduli)
        if len(moduli) != len(residues) or not 0 <= result < product or min(moduli) < 2:
            return False
        if any(math.gcd(a, b) != 1 for i, a in enumerate(moduli) for b in moduli[:i]):
            return False
        if operation == "crt":
            value = int(words[2], 16)
            if any(value % modulus != residue for modulus, residue in zip(moduli, residues)):
                return False
        return all((result - residue) % modulus == 0 for modulus, residue in zip(moduli, residues))
    if operation == "ratrec":
        residue, modulus, n_bound, d_bound = (int(word, 16) for word in words[1:5])
        if modulus < 2 or n_bound < 0 or d_bound < 1 or (n_bound and 2 * n_bound * d_bound >= modulus):
            return False
        expected = fraction(residue, modulus, n_bound, d_bound) if n_bound or residue % modulus == 0 else None
        if words[5] == "none":
            return len(words) == 6 and expected is None
        return expected == (int(words[5], 16), int(words[6], 16))
    return None


def decimal_value(unscaled, scale):
    return Fraction(int(unscaled, 16)) / Fraction(10) ** int(scale)


def rounded(y, mode):
    """A fraction to a whole number, in the seven ways of the library, numbered from 0."""
    floor = y.numerator // y.denominator
    part = y - floor
    if part == 0:
        return floor
    toward_zero, away = (floor, floor + 1) if y > 0 else (floor + 1, floor)
    if mode <= 3:
        return (away, toward_zero, floor + 1, floor)[mode]
    if part != Fraction(1, 2):
        return floor + 1 if part > Fraction(1, 2) else floor
    return (away, toward_zero, floor if floor % 2 == 0 else floor + 1)[mode - 4]


class Calculator:
    """The grammar of the calculator, written again here."""

    def __init__(self, text):
        self.text, self.at = text.split("#")[0], 0

    def peek(self):
        while self.at < len(self.text) and self.text[self.at].isspace():
            self.at += 1
        return self.text[self.at] if self.at < len(self.text) else ""

    def take(self):
        self.at += 1

    def value(self):
        result = self.total()
        if self.peek():
            raise ValueError
        return result

    def total(self):
        result = self.product()
        while self.peek() in ("+", "-") and self.peek():
            operator = self.peek()
            self.take()
            right = self.product()
            result = result + right if operator == "+" else result - right
        return result

    def product(self):
        result = self.power()
        while self.peek() in ("*", "/", "%") and self.peek():
            operator = self.peek()
            self.take()
            right = self.power()
            if operator == "*":
                result *= right
            else:
                result = truncated(result, right)[0 if operator == "/" else 1]
        return result

    def power(self):
        base = self.unary()
        if self.peek() != "^":
            return base
        self.take()
        exponent = self.power()
        if exponent < 0:
            raise ValueError
        return base**exponent

    def unary(self):
        if self.peek() == "+":
            self.take()
            return self.unary()
        if self.peek() == "-":
            self.take()
            return -self.unary()
        if self.peek() == "(":
            self.take()
            result = self.total()
            if self.peek() != ")":
                raise ValueError
            self.take()
            return result
        start = self.at
        while self.at < len(self.text) and (self.text[self.at].isalnum() or self.text[self.at] == "_"):
            self.at += 1
        return int(self.text[start : self.at], 0) if self.text[start : self.at][:1].isdigit() else int("")


def evaluated(text):
    try:
        return Calculator(text).value()
    except (ValueError, ZeroDivisionError):
        return None


def decimals(words):
    operation = words[0]
    if operation == "dstr":
        text, scale = words[3], int(words[2])
        digits_after = len(text.split(".")[1]) if "." in text else 0
        return Fraction(text) == decimal_value(words[1], words[2]) and digits_after == max(scale, 0)
    if operation == "dparse":
        text = words[1].lower()
        mantissa, _, exponent = text.partition("e")
        scale = (len(mantissa.split(".")[1]) if "." in mantissa else 0) - int(exponent or 0)
        return Fraction(text) == decimal_value(words[2], words[3]) and scale == int(words[3])
    if operation in ("dadd", "dsub", "dmul"):
        a, b, r = decimal_value(words[1], words[2]), decimal_value(words[3], words[4]), decimal_value(words[5], words[6])
        s1, s2, scale = int(words[2]), int(words[4]), int(words[6])
        if operation == "dmul":
            return a * b == r and scale == s1 + s2
        return (a + b if operation == "dadd" else a - b) == r and scale == max(s1, s2)
    if operation == "ddiv":
        a, b = decimal_value(words[1], words[2]), decimal_value(words[3], words[4])
        return b != 0 and rounded(a / b * Fraction(10) ** int(words[5]), int(words[6])) == int(words[7], 16)
    if operation == "dscale":
        a = decimal_value(words[1], words[2])
        return rounded(a * Fraction(10) ** int(words[3]), int(words[4])) == int(words[5], 16)
    if operation == "dstrip":
        a, r = decimal_value(words[1], words[2]), decimal_value(words[3], words[4])
        unscaled, scale, before = int(words[3], 16), int(words[4]), int(words[2])
        if a == 0:
            return (unscaled, scale) == (0, 0)
        stripped = scale == 0 or unscaled % 10 != 0 if before > 0 else scale == before
        return a == r and scale <= max(before, 0) + (before < 0) * 0 and stripped and (before <= 0 or scale >= 0)
    if operation == "dcmp":
        a, b = decimal_value(words[1], words[2]), decimal_value(words[3], words[4])
        return int(words[5]) == (a > b) - (a < b)
    if operation == "eval":
        expected = evaluated(" ".join(words[2:]))
        return words[1] == "error" if expected is None else words[1] != "error" and int(words[1], 16) == expected
    return None


def right(words):
    operation = words[0]
    answer = theory(words)
    if answer is None:
        answer = decimals(words)
    if answer is not None:
        return answer
    if operation in ("shl", "shr", "pow"):
        a, count, r = int(words[1], 16), int(words[2]), int(words[3], 16)
        if operation == "shl":
            return a << count == r
        if operation == "shr":
            return shifted(a, count) == r
        return a**count == r
    if operation == "dec":
        a = int(words[1], 16)
        return str(a) == words[2]
    if operation == "f64":
        value = struct.unpack("<d", int(words[1], 16).to_bytes(8, "little"))[0]
        return int(value) == int(words[2], 16)
    if operation in ("f80", "f128"):
        if operation == "f80":
            sign_exponent, digits, places = int(words[1], 16), int(words[2], 16), 63
            refused = sign_exponent & 0x7FFF != 0 and digits >> 63 == 0
        else:
            sign_exponent, digits, places = int(words[1], 16) >> 112, int(words[1], 16) % 2**112, 112
            refused = False
            if sign_exponent & 0x7FFF != 0:
                digits += 2**112
        exponent = sign_exponent & 0x7FFF
        if exponent == 0x7FFF or refused:
            return words[-1] == "none"
        value = digits * Fraction(2) ** (max(exponent, 1) - 16383 - places)
        return (-int(value) if sign_exponent >> 15 else int(value)) == int(words[-1], 16)
    if operation == "divx":
        a, b, q = (int(word, 16) for word in words[1:])
        return b != 0 and q * b == a
    if operation == "cmp":
        a, b, order = int(words[1], 16), int(words[2], 16), int(words[3])
        return order == (a > b) - (a < b)
    numbers = [int(word, 16) for word in words[1:]]
    if operation == "sadd":
        a, b, r = numbers
        return a + b == r
    if operation == "ssub":
        a, b, r = numbers
        return a - b == r
    if operation == "smul":
        a, b, r = numbers
        return a * b == r
    if operation == "sdiv":
        a, b, q, r = numbers
        return b != 0 and (q, r) == truncated(a, b)
    if any(number < 0 for number in numbers):
        return False
    if operation == "add":
        a, b, r = numbers
        return a + b == r
    if operation == "sub":
        a, b, r = numbers
        return a >= b and a - b == r
    if operation == "mul":
        a, b, r = numbers
        return a * b == r
    if operation == "sqr":
        a, r = numbers
        return a * a == r
    if operation == "div":
        a, b, q, r = numbers
        return b > 0 and (q, r) == divmod(a, b)
    return False


def main():
    counts, wrong = {}, 0
    for number, line in enumerate(fileinput.input(), 1):
        words = line.split()
        if not words:
            continue
        counts[words[0]] = counts.get(words[0], 0) + 1
        try:
            ok = right(words)
        except ValueError:
            ok = False
        if not ok:
            wrong += 1
            print(f"line {number} is wrong: {line[:100].rstrip()}", file=sys.stderr)
    print(", ".join(f"{count} {name}" for name, count in sorted(counts.items())) or "no lines")
    return 1 if wrong or not counts else 0


if __name__ == "__main__":
    sys.exit(main())
