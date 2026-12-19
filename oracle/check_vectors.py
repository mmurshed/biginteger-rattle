#!/usr/bin/env python3
"""Checks test vectors against Python's own integers, which share no code with the C++ library.

Reads the lines that `vectors` prints, from standard input or the files named, and exits with 1 if any is wrong.
"""

import fileinput
import sys


def right(words):
    operation, numbers = words[0], [int(word, 16) for word in words[1:]]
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
