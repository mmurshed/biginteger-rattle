#!/usr/bin/env bash
# Compiles the kernels and their driver as ordinary Rust, with the contracts cut out, and runs the test
# vectors through them.
#
# This tests the arithmetic of the code on any host. It says nothing of the contracts or the proofs,
# and Rattle may still refuse the source: only `bazel build //...` on x86-64 Linux answers that.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
export RUSTUP_HOME="$ROOT/.toolchain/rustup" CARGO_HOME="$ROOT/.toolchain/cargo"
OUT="$ROOT/build/twin"
VECTORS="${1:-$ROOT/build/vectors/400.txt}"
mkdir -p "$OUT"

# Clauses, ghost imports and crate marks are Rattle's alone. Inner comments can't stand inside a module.
plain() {
    sed -E \
        -e '/^[[:space:]]*(requires|ensures)( [a-z_]+)? \{.*\}$/d' \
        -e '/^ghost \{.*\};$/d' \
        -e '/^#!\[(targets|total)/d' \
        -e '/^\/\/!/d' "$1"
}

{
    echo '#![allow(unused_labels, stable_features)]'
    echo 'mod limbs {'
    plain "$ROOT/limbs/src/lib.rt"
    echo '}'
    plain "$ROOT/limbs_check/src/main.rs"
} > "$OUT/twin.rs"

"$CARGO_HOME/bin/rustc" +nightly-2026-08-15 --edition 2024 -O -C overflow-checks=on -o "$OUT/twin" "$OUT/twin.rs"
"$OUT/twin" < "$VECTORS"
