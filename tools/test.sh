#!/usr/bin/env bash
# Runs every check that this machine can run.
#
#   tools/test.sh
#
# 1. AnTT checks the specification and the laws.
# 2. The C++ library prints test vectors, and Python's integers confirm each of them.
# 3. Every crate is compiled as plain Rust, and the driver runs each routine over the vectors.
#
# What this does not do is run the Rattle compiler, which needs x86-64 Linux: see README.md.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"

"$ROOT/tools/check.sh"
"$ROOT/tools/twin.py" build
for GROUP in "core 3072" "signed 8000" "theory 2000" "decimal 0"; do
    set -- $GROUP
    "$ROOT/tools/vectors.sh" "$1" "$2"
    printf '%s: ' "$1"
    "$ROOT/tools/twin.py" run drive < "$ROOT/build/vectors/$1-$2.txt"
done
