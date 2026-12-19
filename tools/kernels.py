#!/usr/bin/env python3
"""Runs the kernels of limbs/specs/Code.antt on this processor, outside Rattle, and times them.

    tools/kernels.py             build, test and time (x86-64 Linux with AVX2 and GNU MP)
    tools/kernels.py assembly    print them as GNU assembly, on any host

AnTT proves the code against Rattle's model of the processor. This runs the same instructions on a real
one: it reads them from Code.antt and has the system's assembler encode them. So it tests the code and the
model, and not the bytes that Rattle's own encoder makes. oracle/kernels.cpp has the tests and the times.
"""

import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
REGISTERS = {"rax", "rbx", "rcx", "rdx", "rsi", "rdi", "rbp", "rsp", "al", *(f"r{n}" for n in range(8, 16))}
PLAIN = {"mov", "lea", "add", "adc", "sub", "sbb", "cmp", "inc", "dec", "mulx", "ret", "setc", "shr"}


def operand(text):
    if text in REGISTERS or text.isdigit():
        return text
    words = re.sub(r"\(minus (\d+)\)", r"-\1", text.strip("()") + ")" * text.count("(minus")).replace(")", "").split()
    if words[0] == "imm" and len(words) == 2:
        return words[1]
    if words[0] == "at" and words[1] in REGISTERS and len(words) == 3:
        return f"[{words[1]} + {words[2]}]"
    if words[0] == "indexed" and {words[1], words[2]} <= REGISTERS and len(words) == 5:
        return f"[{words[1]} + {words[2]}*{words[3]} + {words[4]}]"
    sys.exit(f"tools/kernels.py cannot read the operand {text}")


def instruction(name, text):
    word, _, rest = text.partition(" ")
    if word == "label":
        return f".L{name}_{rest}:"
    if word in ("jz", "jnz"):
        return f"    {word} .L{name}_{rest}"
    if word not in PLAIN:
        sys.exit(f"tools/kernels.py does not know the instruction {text}")
    operands = re.findall(r"\((?:[^()]|\([^()]*\))*\)|[^\s()]+", rest)
    return f"    {word} " + ", ".join(map(operand, operands))


def assembly():
    source = re.sub(r"--.*", "", (ROOT / "limbs" / "specs" / "Code.antt").read_text())
    bodies = re.findall(r"^(\w+) = machine_code \[(.*?)\]", source, re.M | re.S)
    if len(bodies) != 7:
        sys.exit(f"expected seven kernels in Code.antt and found {len(bodies)}")
    lines = [".intel_syntax noprefix", ".text"]
    for name, body in bodies:
        lines += [f".globl code_{name}", ".p2align 5", f"code_{name}:"]
        lines += [instruction(name, " ".join(text.split())) for text in body.split(",")]
    return "\n".join(lines + ['.section .note.GNU-stack,"",@progbits', ""])


def main(words):
    if words == ["assembly"]:
        print(assembly(), end="")
        return 0
    if words:
        print(__doc__, file=sys.stderr)
        return 2
    folder = ROOT / "build" / "kernels"
    folder.mkdir(parents=True, exist_ok=True)
    (folder / "code.s").write_text(assembly())
    program = folder / "kernels"
    subprocess.run(
        ["c++", "-std=c++20", "-O3", "-march=native", "-Wall", "-I", ROOT / "oracle" / "biginteger" / "include",
         ROOT / "oracle" / "kernels.cpp", folder / "code.s", "-lgmp", "-o", program], check=True)
    return subprocess.run([program]).returncode


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
