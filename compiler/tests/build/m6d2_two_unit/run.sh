#!/bin/sh
# M6d2/M6e: two-unit build, @fnsum in .sci, --force rebuild, and --restrict=off.
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
CRAFT=${CRAFT:-$ROOT/build/craft}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-m6d2.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

cat >"$TMP/util.craft" <<'EOF'
pub fn add(a: i32, b: i32) -> i32 {
    return a + b;
}
EOF

cat >"$TMP/main.craft" <<'EOF'
use u = include("util.craft");
use io = cinclude("stdio.h");

fn main() -> i32 {
    const s: i32 = u.add(19, 23);
    unsafe { io.printf("sum=%d\n", s); }
    if s != 42 { return 1; }
    return 0;
}
EOF

mkdir -p "$TMP/sci" "$TMP/out" "$TMP/out_nr"

# 1. Two-unit build with --strict-c
(cd "$TMP" && "$CRAFT" build --strict-c -I "$TMP" --sci-dir "$TMP/sci" \
    --out-dir "$TMP/out" -o "$TMP/out/prog" main.craft)
out=$("$TMP/out/prog")
[ "$out" = "sum=42" ] || { echo "expected sum=42, got: $out" >&2; exit 1; }

# 2. Verify @fnsum section was emitted into util.crafti
grep -q '@fnsum' "$TMP/sci/util.crafti" || {
    echo "expected @fnsum in $TMP/sci/util.crafti" >&2
    cat "$TMP/sci/util.crafti" >&2
    exit 1
}

# 3. Rebuild with --force
(cd "$TMP" && "$CRAFT" build --force --strict-c -I "$TMP" --sci-dir "$TMP/sci" \
    --out-dir "$TMP/out" -o "$TMP/out/prog" main.craft)
out2=$("$TMP/out/prog")
[ "$out2" = "sum=42" ] || { echo "expected sum=42 after --force, got: $out2" >&2; exit 1; }

# 4. Build with --restrict=off
(cd "$TMP" && "$CRAFT" build --restrict=off --strict-c -I "$TMP" \
    --sci-dir "$TMP/sci" --out-dir "$TMP/out_nr" -o "$TMP/out_nr/prog" main.craft)
out3=$("$TMP/out_nr/prog")
[ "$out3" = "sum=42" ] || { echo "expected sum=42 with --restrict=off, got: $out3" >&2; exit 1; }

exit 0
