#!/usr/bin/env bash
# Plants one bug and reports whether the test vectors notice it. The file is restored afterwards.
#
#   tools/plant.sh FILE OLD NEW VECTORS [SECONDS]
#
# OLD must occur exactly once in FILE. A planted bug may make a routine loop without end, so the run
# is stopped after SECONDS (60 by default), which counts as noticed. Exits 0 if the bug was noticed.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
FILE="$ROOT/$1" OLD="$2" NEW="$3" VECTORS="$4" LIMIT="${5:-60}"

cp "$FILE" "$FILE.keep"
trap 'mv "$FILE.keep" "$FILE"' EXIT
python3 - "$FILE" "$OLD" "$NEW" <<'PY'
import pathlib, sys
path, old, new = pathlib.Path(sys.argv[1]), sys.argv[2], sys.argv[3]
text = path.read_text()
if text.count(old) != 1:
    sys.exit(f"{path}: the text to replace occurs {text.count(old)} times, not once")
path.write_text(text.replace(old, new))
PY
if ! "$ROOT/tools/twin.py" build > "$ROOT/build/plant.log" 2>&1; then
    echo "the planted version does not compile, so this says nothing: see build/plant.log"
    exit 2
fi
set +e
(perl -e 'alarm shift; exec @ARGV' "$LIMIT" "$ROOT/build/twin/target/release/drive" < "$VECTORS" > "$ROOT/build/plant.log" 2>&1) 2> /dev/null
CODE=$?
set -e
WRONG="$(grep -c 'is wrong' "$ROOT/build/plant.log" || true)"
case "$CODE" in
    0) echo "NOT NOTICED: $(tail -1 "$ROOT/build/plant.log")"; exit 1 ;;
    1) echo "noticed: $(tail -1 "$ROOT/build/plant.log")" ;;
    142) echo "noticed: $WRONG wrong, then no end within $LIMIT seconds" ;;
    *) echo "noticed: $WRONG wrong, then $(grep -m1 -A1 panicked "$ROOT/build/plant.log" | tail -1)" ;;
esac
