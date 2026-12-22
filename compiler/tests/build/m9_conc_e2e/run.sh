#!/bin/sh
# M9c: end-to-end build & run of structured concurrency (scope + select) with --strict-c.
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
CRAFT=${CRAFT:-$ROOT/build/craft}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-m9-e2e.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

cat >"$TMP/conc_app.craft" <<'EOF'
use io = cinclude("stdio.h");

fn main() -> i32 {
    var x: i32 = 0;
    scope {
        x = 10;
    }
    const y: i32 = select {
        default => { 32 }
    };
    const total: i32 = x + y;
    unsafe { io.printf("total=%d\n", total); }
    if total != 42 { return 1; }
    return 0;
}
EOF

mkdir -p "$TMP/sci" "$TMP/out"
(cd "$TMP" && "$CRAFT" build --strict-c --sci-dir "$TMP/sci" \
    --out-dir "$TMP/out" -o "$TMP/out/conc_app" conc_app.craft)
out=$("$TMP/out/conc_app")
[ "$out" = "total=42" ] || { echo "expected total=42, got: $out" >&2; exit 1; }

exit 0
