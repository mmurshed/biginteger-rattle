#!/usr/bin/env python3
"""Checks test vectors against Python's own integers, which share no code with the C++ library.

Reads the lines that `vectors` prints, from standard input or the files named, and exits with 1 if any is wrong.
"""

import fileinput
import sys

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


def right(words):
    operation = words[0]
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
