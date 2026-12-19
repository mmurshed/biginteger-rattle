#!/usr/bin/env bash
# Sets up the pinned Rattle toolchain under .toolchain/, touching nothing outside this repository.
#
#   tools/toolchain.sh           fetch Rattle at the pinned commit and build AnTT (any host with a C compiler)
#   tools/toolchain.sh rattle    also bootstrap the Rattle compiler (x86-64 Linux with AVX2, 32 GiB, 4-6 hours)
#
# AnTT checks the specs and the lemmas that cite no goal, so it is enough for specs/ and lemmas/.
# Contracts on code, and everything that runs, need the Rattle compiler.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TC="$ROOT/.toolchain"
RATTLE_COMMIT=3237c1496bb7566637d2bacf51c67d8c984d4e56

export RUSTUP_HOME="$TC/rustup"
export CARGO_HOME="$TC/cargo"
mkdir -p "$TC"

if [ ! -d "$TC/rattle/.git" ]; then
    git init --quiet "$TC/rattle"
    git -C "$TC/rattle" remote add origin https://github.com/anthropics/rattle.git
fi
if [ "$(git -C "$TC/rattle" rev-parse HEAD 2>/dev/null || true)" != "$RATTLE_COMMIT" ]; then
    git -C "$TC/rattle" fetch --quiet --depth 1 origin "$RATTLE_COMMIT"
    git -C "$TC/rattle" checkout --quiet FETCH_HEAD
fi

if [ ! -x "$CARGO_HOME/bin/rustup" ]; then
    curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs |
        sh -s -- -y --no-modify-path --default-toolchain none
fi
export PATH="$CARGO_HOME/bin:$PATH"

# rust-toolchain.toml in antt/ pins the compiler, and rustup fetches it on first use.
(cd "$TC/rattle/antt" && cargo build --release -p antt -p antt-core)
echo "antt: $TC/rattle/antt/target/release/antt"

if [ "${1:-}" = "rattle" ]; then
    if [ "$(uname -s)-$(uname -m)" != "Linux-x86_64" ]; then
        echo "The Rattle compiler only builds and runs on x86-64 Linux." >&2
        exit 1
    fi
    (cd "$TC/rattle/antt" && rustup target add x86_64-unknown-linux-musl)
    (cd "$TC/rattle/rattle" && ./bootstrap.sh)
    echo "rattle: $TC/rattle/rattle/build/rattle"
fi
