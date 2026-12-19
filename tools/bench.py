#!/usr/bin/env python3
"""Times this port, the C++ library it follows and GNU MP on the same operands.

    tools/bench.py                     the whole table, with one thread each
    tools/bench.py --quick             fewer sizes and shorter runs
    tools/bench.py --only mul,div      some operations
    tools/bench.py --threads all       the port and the C++ library with the threads they choose; GNU MP has one
    tools/bench.py --rattle PATH       time this build of //bench, such as bazel-bin/bench/bench
    tools/bench.py --csv FILE          write the medians to a file as well

Without --rattle, the port is the plain-Rust build of tools/twin.py. That is the same source through
rustc and not through the Rattle compiler, so its times only hint at Rattle's. It is built twice:
with overflow checks, as the Rust dialect has them, and without, as the proved kernels would run.

The three libraries take turns, and the table has the median of the rounds. Every result is compared
by checksum, and a difference is an error. Needs GNU MP (brew install gmp, apt install libgmp-dev).
"""

import argparse
import os
import pathlib
import platform
import statistics
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

BALANCED = [1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 16384, 65536, 262144]
CASES = {
    "add": [(n, n) for n in (1, 4, 16, 64, 1024, 16384, 262144)],
    "sub": [(n, n) for n in (1, 4, 16, 64, 1024, 16384, 262144)],
    "mul": [(n, n) for n in BALANCED] + [(1200, 1200), (2500, 2500), (1024, 16), (4096, 256), (65536, 2048), (100000, 100000)],
    "sqr": [(n, 0) for n in BALANCED],
    "div": [(2 * n, n) for n in BALANCED if n <= 65536] + [(1024, 1), (1024, 1000), (16384, 256)],
    "divexact": [(2 * n, n) for n in (2, 8, 32, 128, 512, 2048, 16384)],
    "gcd": [(n, n) for n in (1, 4, 16, 64, 256, 1024, 4096, 16384)],
    "xgcd": [(n, n) for n in (1, 4, 16, 64, 256, 1024)],
    "powmod": [(n, n) for n in (1, 4, 8, 16, 32, 64)],
    "sqrt": [(n, 0) for n in (2, 4, 16, 64, 256, 1024, 4096, 16384)],
    "print": [(n, 0) for n in (1, 4, 16, 64, 256, 1024, 4096, 16384)],
    "parse": [(n, 0) for n in (1, 4, 16, 64, 256, 1024, 4096, 16384)],
    "factorial": [(n, 0) for n in (20, 100, 1000, 10000, 100000)],
    "binomial": [(100, 50), (1000, 500), (10000, 5000), (100000, 50000)],
}
QUICK_MOST = 4096
UNITS = {"factorial": "n", "binomial": "n, k"}


def need(command, environment=None):
    if subprocess.run(command, env=environment, stdout=subprocess.DEVNULL).returncode != 0:
        sys.exit(f"failed: {' '.join(map(str, command))}")


def build_native(threads):
    """The C++ program, whose library takes its threads as it is compiled."""
    environment = dict(os.environ)
    if platform.system() == "Darwin" and "DEVELOPER_DIR" not in environment:
        # See tools/vectors.sh: Xcode's linker can be older than the SDK.
        probe = subprocess.run(["cc", "-x", "c", "-", "-o", "/dev/null"], input=b"int main(void) { return 0; }", capture_output=True)
        if probe.returncode != 0:
            environment["DEVELOPER_DIR"] = "/Library/Developer/CommandLineTools"
    folder = ROOT / "build" / f"bench-{'one' if threads == 1 else 'all'}"
    flags = "-DBIGMATH_USE_THREADS=0" if threads == 1 else ""
    need(["cmake", "-S", ROOT / "oracle", "-B", folder, "-DCMAKE_BUILD_TYPE=Release", "-DORACLE_NATIVE=ON", f"-DCMAKE_CXX_FLAGS={flags}"], environment)
    need(["cmake", "--build", folder, "--target", "bench", "-j"], environment)
    return folder / "bench"


def build_twin(checks):
    """The port through rustc. Each kind has a folder of its own, so that neither is built again."""
    environment = dict(os.environ)
    target = ROOT / "build" / ("bench-checked" if checks else "bench-unchecked")
    environment["CARGO_TARGET_DIR"] = str(target)
    environment["CARGO_PROFILE_RELEASE_OVERFLOW_CHECKS"] = "true" if checks else "false"
    need([ROOT / "tools" / "twin.py", "build"], environment)
    return target / "release" / "bench"


def measure(command, cases):
    text = "".join(f"{operation} {n} {m}\n" for operation, n, m in cases)
    done = subprocess.run([str(word) for word in command], input=text, capture_output=True, text=True)
    if done.returncode != 0:
        sys.exit(f"{command[0]} failed: {done.stderr.strip()}")
    results = {}
    for line in done.stdout.splitlines():
        operation, n, m, time, checksum = line.split()
        results[operation, int(n), int(m)] = float(time), checksum
    return results


def shown(nanoseconds):
    for unit, size in (("s", 1e9), ("ms", 1e6), ("us", 1e3)):
        if nanoseconds >= size:
            return f"{nanoseconds / size:.3g} {unit}" if nanoseconds < 999.5 * size else f"{nanoseconds / size:.0f} {unit}"
    return f"{nanoseconds:.3g} ns"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--quick", action="store_true")
    parser.add_argument("--only", default="")
    parser.add_argument("--threads", choices=("one", "all"), default="one")
    parser.add_argument("--rattle", type=pathlib.Path)
    parser.add_argument("--rounds", type=int, default=0)
    parser.add_argument("--csv", type=pathlib.Path)
    options = parser.parse_args()

    names = options.only.split(",") if options.only else list(CASES)
    for name in names:
        if name not in CASES:
            parser.error(f"unknown operation {name}: the operations are {', '.join(CASES)}")
    cases = [(name, n, m) for name in names for n, m in CASES[name]]
    if options.quick:
        cases = [case for case in cases if case[1] <= QUICK_MOST]
    rounds = options.rounds or (3 if options.quick else 5)
    milliseconds = 5 if options.quick else 20

    threads = 1 if options.threads == "one" else 0
    native = build_native(threads)
    if options.rattle:
        port = [("rattle", [options.rattle, threads, milliseconds])]
    else:
        port = [("port", [build_twin(True), threads, milliseconds]), ("port, unchecked", [build_twin(False), threads, milliseconds])]
    libraries = port + [("C++", [native, "bigmath", milliseconds]), ("GMP", [native, "gmp", milliseconds])]

    times = {name: {case: [] for case in cases} for name, _ in libraries}
    checksums = {}
    for turn in range(rounds):
        # Another library goes first each round, so that none always runs on the warmest machine.
        for name, command in libraries[turn % len(libraries):] + libraries[: turn % len(libraries)]:
            print(f"round {turn + 1} of {rounds}: {name}          ", end="\r", file=sys.stderr)
            for case, (time, checksum) in measure(command, cases).items():
                times[name][case].append(time)
                if checksums.setdefault(case, checksum) != checksum:
                    sys.exit(f"{name} gives another result than the others for {case}")
    median = {name: {case: statistics.median(times[name][case]) for case in cases} for name, _ in libraries}

    first = port[-1][0]
    heads = [name for name, _ in libraries] + [f"{first} / C++", f"{first} / GMP", "C++ / GMP"]
    print(f"{platform.machine()} {platform.system()}, {options.threads} thread{'s' if threads == 0 else ''}, "
          f"median of {rounds} rounds, all results equal. A ratio above 1 is slower.")
    for name in names:
        print(f"\n{name} ({UNITS.get(name, 'limbs')})")
        print(f"{'':>16}" + "".join(f"{head:>{max(len(head) + 2, 11)}}" for head in heads))
        for case in (case for case in cases if case[0] == name):
            row = [median[library][case] for library, _ in libraries]
            mine, cpp, gmp = median[first][case], median["C++"][case], median["GMP"][case]
            cells = [shown(time) for time in row] + [f"{ratio:.2f}" for ratio in (mine / cpp, mine / gmp, cpp / gmp)]
            size = f"{case[1]} x {case[2]}" if case[2] else str(case[1])
            print(f"{size:>16}" + "".join(f"{cell:>{max(len(head) + 2, 11)}}" for head, cell in zip(heads, cells)))
    if options.csv:
        lines = ["operation,n,m," + ",".join(f'"{name} (ns)"' for name, _ in libraries)]
        lines += [",".join(map(str, case)) + "," + ",".join(f"{median[name][case]:.2f}" for name, _ in libraries) for case in cases]
        options.csv.write_text("\n".join(lines) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
