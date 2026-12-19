#!/bin/sh
# M6d2/M6e: two-unit build, @fnsum in .sci, --force rebuild, and --restrict=off.
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
SAFEC=${SAFEC:-$ROOT/build/safec}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/safec-m6d2.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

cat >"$TMP/util.sc" <<'EOF'
pub fn add(a: i32, b: i32) -> i32 {
    return a + b;
}
EOF

cat >"$TMP/main.sc" <<'EOF'
use u = include("util.sc");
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
(cd "$TMP" && "$SAFEC" build --strict-c -I "$TMP" --sci-dir "$TMP/sci" \
    --out-dir "$TMP/out" -o "$TMP/out/prog" main.sc)
out=$("$TMP/out/prog")
[ "$out" = "sum=42" ] || { echo "expected sum=42, got: $out" >&2; exit 1; }

# 2. Verify @fnsum section was emitted into util.sci
grep -q '@fnsum' "$TMP/sci/util.sci" || {
    echo "expected @fnsum in $TMP/sci/util.sci" >&2
    cat "$TMP/sci/util.sci" >&2
    exit 1
}

# 3. Rebuild with --force
(cd "$TMP" && "$SAFEC" build --force --strict-c -I "$TMP" --sci-dir "$TMP/sci" \
    --out-dir "$TMP/out" -o "$TMP/out/prog" main.sc)
out2=$("$TMP/out/prog")
[ "$out2" = "sum=42" ] || { echo "expected sum=42 after --force, got: $out2" >&2; exit 1; }

# 4. Build with --restrict=off
(cd "$TMP" && "$SAFEC" build --restrict=off --strict-c -I "$TMP" \
    --sci-dir "$TMP/sci" --out-dir "$TMP/out_nr" -o "$TMP/out_nr/prog" main.sc)
out3=$("$TMP/out_nr/prog")
[ "$out3" = "sum=42" ] || { echo "expected sum=42 with --restrict=off, got: $out3" >&2; exit 1; }

exit 0
