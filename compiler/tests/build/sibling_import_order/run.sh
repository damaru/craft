#!/bin/sh
# ./ sibling module identity must not depend on discovery order: qdep/b.craft
# imports ./a.craft while the root also imports qdep/a.craft; both must use
# the canonical qdep/a identity.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
CRAFT=${CRAFT:-$ROOT/build/craft}
TIMEOUT=${TIMEOUT:-60}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-sibling-order.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
run() {
    if command -v timeout >/dev/null 2>&1; then timeout "$TIMEOUT" "$@"; else "$@"; fi
}
mkdir -p "$TMP/qdep"
cat >"$TMP/qdep/a.craft" <<'SC'
pub fn f() -> i32 { return 7; }
SC
cat >"$TMP/qdep/b.craft" <<'SC'
use a = include("./a.craft");
pub fn g() -> i32 { return a.f() + 1; }
SC
cat >"$TMP/main.craft" <<'SC'
use b = include("qdep/b.craft");
use a = include("qdep/a.craft");
fn main() -> i32 { if b.g() + a.f() == 15 { return 0; } return 1; }
SC
(cd "$TMP" && run "$CRAFT" build --target linux-x86_64 --build-dir "$TMP/out" main.craft -o "$TMP/prog" >"$TMP/build.log" 2>&1)
run "$TMP/prog"
exit 0
