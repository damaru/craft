#!/bin/sh
# Parallel build (`-j`/`--jobs`): independent imports build concurrently and
# imports still wait for their dependencies' interfaces.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
CRAFT=${CRAFT:-$ROOT/build/craft}
TIMEOUT=${TIMEOUT:-60}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-jobs.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
run() {
    if command -v timeout >/dev/null 2>&1; then timeout "$TIMEOUT" "$@"; else "$@"; fi
}
cat >"$TMP/a.craft" <<'SC'
pub fn value() -> i32 { return 10; }
SC
cat >"$TMP/b.craft" <<'SC'
use a = include(./a.craft);
pub fn value() -> i32 { return a.value() + 11; }
SC
cat >"$TMP/c.craft" <<'SC'
use a = include(./a.craft);
pub fn value() -> i32 { return a.value() + 20; }
SC
cat >"$TMP/main.craft" <<'SC'
use b = include(./b.craft);
use c = include(./c.craft);
fn main() -> i32 { return b.value() + c.value() - 51; }
SC
mkdir -p "$TMP/out"
(cd "$TMP" && run "$CRAFT" build --target linux-x86_64 -j 4 \
    --build-dir "$TMP/out" main.craft -o "$TMP/prog" >"$TMP/build.log" 2>&1)
run "$TMP/prog"
for f in a.o b.o c.o; do
    [ -f "$TMP/out/$f" ] || { echo "missing $f" >&2; exit 1; }
done
set +e
(cd "$TMP" && run "$CRAFT" build --jobs 0 main.craft -o "$TMP/bad" \
    >"$TMP/bad.log" 2>&1)
rc=$?
set -e
[ "$rc" -eq 2 ] || { echo "bad --jobs returned $rc" >&2; exit 1; }
grep -q -- '--jobs needs an integer' "$TMP/bad.log"
exit 0
