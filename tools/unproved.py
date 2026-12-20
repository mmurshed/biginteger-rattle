#!/usr/bin/env python3
"""Compiles a program of the port with the Rattle compiler and no proofs, without Bazel. x86-64 Linux.

    tools/unproved.py bench build/bench.out -O3 --whole-program
    tools/unproved.py drive build/drive.out

It takes about a second. No theorem covers the result, and the `asm fn`s run their loops in Rattle.
`RATTLE` names the compiler if it is not at .toolchain/rattle/rattle/build/rattle.
"""

import os
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
RATTLE = ROOT / ".toolchain" / "rattle" / "rattle"
LIBRARY = ["core", "os", "access", "heap", "global", "alloc", "std"]


def collect(folder, crates):
    """Adds the crate in this folder after those that it needs, and returns its name."""
    rule = re.search(r'rattle_(?:library|binary)\(\s*name = "(\w+)".*?\n\)', (folder / "BUILD.bazel").read_text(), re.S)
    name = rule.group(1)
    if name not in crates:
        listed = re.search(r"deps = \[(.*?)\]", rule.group(0), re.S)
        needed = ["core"]
        for outside, path in re.findall(r'"(@rattle)?//([\w/]+)"', listed.group(1) if listed else ""):
            base = RATTLE if outside or folder.is_relative_to(RATTLE) else ROOT
            needed.append(collect(base / path, crates))
        root = next(path for end in ("lib.rt", "main.rt", "lib.rs", "main.rs") if (path := folder / "src" / end).exists())
        crates[name] = root, needed
    return name


def main(words):
    if len(words) < 2:
        print(__doc__, file=sys.stderr)
        return 2
    program, output, *options = words
    crates = {"core": (RATTLE / "library" / "core" / "src" / "lib.rt", [])}
    collect(ROOT / program, crates)
    sources = [f"{name}={','.join([str(root), *needed])}" for name, (root, needed) in crates.items()]
    compiler = os.environ.get("RATTLE", str(RATTLE / "build" / "rattle"))
    command = [compiler, "build", "--unproved", "--crate-name", program, "--output", output]
    return subprocess.run([*command, "--library-crates", ",".join(LIBRARY), *options, *sources]).returncode


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
