#!/usr/bin/env bash
# Builds the C++ library under oracle/, prints its test vectors to build/vectors/, and checks each
# line against Python's integers.
#
#   tools/vectors.sh [MOST]    MOST is the largest length in limbs, 400 by default
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
MOST="${1:-400}"

git -C "$ROOT" submodule update --init oracle/biginteger

# On a Mac, Xcode's linker can be older than the SDK that is selected, and then nothing links.
if [ "$(uname -s)" = Darwin ] && [ -z "${DEVELOPER_DIR:-}" ] &&
    ! echo 'int main(void) { return 0; }' | cc -x c - -o /dev/null 2> /dev/null; then
    export DEVELOPER_DIR=/Library/Developer/CommandLineTools
fi
cmake -S "$ROOT/oracle" -B "$ROOT/build/oracle" -DCMAKE_BUILD_TYPE=Release > /dev/null
cmake --build "$ROOT/build/oracle" --target vectors -j > /dev/null

mkdir -p "$ROOT/build/vectors"
"$ROOT/build/oracle/vectors" "$MOST" > "$ROOT/build/vectors/$MOST.txt"
python3 "$ROOT/oracle/check_vectors.py" "$ROOT/build/vectors/$MOST.txt"
echo "build/vectors/$MOST.txt"
