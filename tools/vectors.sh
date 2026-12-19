#!/usr/bin/env bash
# Builds the C++ library under oracle/, prints its test vectors to build/vectors/, and checks each
# line against Python's integers.
#
#   tools/vectors.sh [GROUP [MOST]]    GROUP is `core` by default, and MOST the largest length in limbs, 1024
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GROUP="${1:-core}"
MOST="${2:-1024}"

git -C "$ROOT" submodule update --init oracle/biginteger

# On a Mac, Xcode's linker can be older than the SDK that is selected, and then nothing links.
if [ "$(uname -s)" = Darwin ] && [ -z "${DEVELOPER_DIR:-}" ] &&
    ! echo 'int main(void) { return 0; }' | cc -x c - -o /dev/null 2> /dev/null; then
    export DEVELOPER_DIR=/Library/Developer/CommandLineTools
fi
cmake -S "$ROOT/oracle" -B "$ROOT/build/oracle" -DCMAKE_BUILD_TYPE=Release > /dev/null
cmake --build "$ROOT/build/oracle" --target vectors -j > /dev/null

mkdir -p "$ROOT/build/vectors"
"$ROOT/build/oracle/vectors" "$GROUP" "$MOST" > "$ROOT/build/vectors/$GROUP-$MOST.txt"
python3 "$ROOT/oracle/check_vectors.py" "$ROOT/build/vectors/$GROUP-$MOST.txt"
echo "build/vectors/$GROUP-$MOST.txt"
