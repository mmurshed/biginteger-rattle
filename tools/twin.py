#!/usr/bin/env python3
"""Builds every crate as ordinary Rust, with what is Rattle's alone cut out, and runs it.

    tools/twin.py build              build all crates
    tools/twin.py run BINARY [ARGS]  build, then run a binary crate with this process's standard input
    tools/twin.py test               build, then run every crate's #[test] functions

This tests what the code computes, on any host. It says nothing of the contracts or the proofs, and
Rattle may still refuse the source: only `bazel build //...` on x86-64 Linux answers that.

The twin of a crate is its `src/` with each `.rt` file renamed to `.rs`, and without clauses
(`requires`, `ensures`), ghost code (`ghost { .. };`, `prove! { .. };`, ghost fields, `impl Model`),
Rattle's attributes, and `Drop` in a `derive`. Of an `asm fn` it keeps the reference in Rattle, so the
machine code does not run here. Overflow checks are on, as in Rattle's Rust dialect.
"""

import os
import pathlib
import platform
import re
import shutil
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "build" / "twin"
TOOLCHAIN = "nightly-2026-08-15"

ATTRIBUTE = re.compile(
    r"^\s*#!?\[(dialect\(Rust\)|targets\(.*\)|total|never_panics|partial|unconfined)\]\s*$"
)
CLAUSE = re.compile(r'^\s*((requires|ensures|always|panics_only_if)\b|for\s+"x86-64-v\d")')
GHOST = re.compile(r"^\s*(ghost\b|prove!\s*\{|impl\s+Model\s+for\b|use\s+std::marker::Model\s*;)")
ASM = re.compile(r"^(\s*(pub(\([^)]*\))?\s+)?)asm fn\b")
DERIVE = re.compile(r"#\[derive\(([^)]*)\)\]")


def crates():
    """Each crate's folder, kind and dependencies, from its Bazel file."""
    found = {}
    for build in sorted(ROOT.glob("*/BUILD.bazel")):
        text = build.read_text()
        rule = re.search(r'rattle_(library|binary)\(\s*name = "(\w+)"', text)
        if rule:
            found[rule.group(2)] = (build.parent, rule.group(1), re.findall(r'"//(\w+)"', text))
    return found


def depth(line):
    """How many more braces the line opens than it closes, outside strings and comments."""
    line = re.sub(r'"(\\.|[^"\\])*"', '""', line)
    line = re.sub(r"'(\\.|[^'\\])'", "''", line)
    line = line.split("//")[0]
    return line.count("{") - line.count("}")


def derive(match):
    kept = [name.strip() for name in match.group(1).split(",") if name.strip() != "Drop"]
    return f"#[derive({', '.join(kept)})]" if kept else ""


def plain(text):
    """The text as ordinary Rust."""
    lines, out, at = text.split("\n"), [], 0
    while at < len(lines):
        line = lines[at]
        if ATTRIBUTE.match(line):
            at += 1
        elif CLAUSE.match(line) or GHOST.match(line):
            # A clause or a ghost item ends where its braces close.
            open_braces = depth(line)
            while open_braces > 0:
                at += 1
                open_braces += depth(lines[at])
            at += 1
        else:
            out.append(ASM.sub(r"\1fn", DERIVE.sub(derive, line)))
            at += 1
    return "\n".join(out)


def write(path, text):
    """Writes only what changed, so that Cargo rebuilds only that."""
    if not path.exists() or path.read_text() != text:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)


def generate():
    found = crates()
    kept = set()
    for name, (folder, kind, deps) in found.items():
        target = OUT / name
        for source in sorted((folder / "src").rglob("*")):
            if source.suffix in (".rt", ".rs"):
                twin = target / "src" / source.relative_to(folder / "src").with_suffix(".rs")
                text = plain(source.read_text())
                if source.stem in ("lib", "main") and any("std::simd" in other.read_text() for other in source.parent.rglob("*.r[ts]")):
                    # Vectors are stable in Rattle and not yet in Rust.
                    text = text.replace("\n\n", "\n\n#![feature(portable_simd)]\n\n", 1)
                write(twin, text)
                kept.add(twin)
        manifest = [f'[package]\nname = "{name}"\nversion = "0.0.0"\nedition = "2024"\n']
        manifest.append("[dependencies]")
        manifest += [f'{dep} = {{ path = "../{dep}" }}' for dep in deps]
        write(target / "Cargo.toml", "\n".join(manifest) + "\n")
        kept.add(target / "Cargo.toml")
    members = ", ".join(f'"{name}"' for name in found)
    write(
        OUT / "Cargo.toml",
        f'[workspace]\nresolver = "3"\nmembers = [{members}]\n\n'
        "[profile.release]\noverflow-checks = true\ndebug = 1\n",
    )
    # A source that was deleted or renamed must not linger in the twin.
    for name in found:
        for stale in (OUT / name / "src").rglob("*.rs"):
            if stale not in kept:
                stale.unlink()
    for folder in OUT.iterdir():
        if folder.is_dir() and folder.name not in found and folder.name != "target":
            shutil.rmtree(folder)
    return found


def cargo(*words):
    environment = dict(os.environ)
    environment["RUSTUP_HOME"] = str(ROOT / ".toolchain" / "rustup")
    environment["CARGO_HOME"] = str(ROOT / ".toolchain" / "cargo")
    flags = "-A unused_labels -D warnings -A dead_code"
    if platform.machine() in ("x86_64", "AMD64"):
        # Rattle's own baseline has AVX2 and BMI2, where rustc's has neither. TWIN_CPU names another.
        flags += " -C target-cpu=" + os.environ.get("TWIN_CPU", "x86-64-v3")
    environment["RUSTFLAGS"] = flags
    command = [str(ROOT / ".toolchain" / "cargo" / "bin" / "cargo"), f"+{TOOLCHAIN}", *words]
    return subprocess.run(command, cwd=OUT, env=environment).returncode


def main(words):
    if not words or words[0] not in ("build", "run", "test"):
        print(__doc__, file=sys.stderr)
        return 2
    OUT.mkdir(parents=True, exist_ok=True)
    generate()
    status = cargo("build", "--release", "--offline", "--quiet")
    if status != 0 or words[0] == "build":
        return status
    if words[0] == "test":
        return cargo("test", "--release", "--offline", "--quiet")
    binary = OUT / "target" / "release" / words[1]
    return subprocess.run([str(binary), *words[2:]]).returncode


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
