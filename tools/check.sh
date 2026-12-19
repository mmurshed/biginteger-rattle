#!/usr/bin/env bash
# Checks every specs/ folder with AnTT alone. Exit 0 means that no file has a hole or an error.
#
# This covers the definitions and the laws that cite no goal. The contracts on code, the loop invariants
# and the proofs under proofs/ need the Rattle compiler: `bazel build //...` on x86-64 Linux.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ANTT="$ROOT/.toolchain/rattle/antt/target/release/antt"
[ -x "$ANTT" ] || { echo "No antt yet: run tools/toolchain.sh first." >&2; exit 2; }
export ANTT_CACHE_DIR="${ANTT_CACHE_DIR:-$ROOT/.antt-cache}"

status=0
for project in "$ROOT"/check/*/; do
    echo "== $(basename "$project")"
    (cd "$project" && "$ANTT" check "$@" src) || status=$?
done
exit $status
