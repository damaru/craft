#!/bin/sh
# M7e: end-to-end @laws emission in .sci and lchk_gate / lchk_proofdeps during build/link.
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
SAFEC=${SAFEC:-$ROOT/build/safec}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/safec-m7-sci.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

cat >"$TMP/math_laws.sc" <<'EOF'
pub fn inc(x: u8) -> u8 {
    return x + 1;
}

theorem inc_id(x: u8) -> eq(u8, x + 0, x) by test(all());
EOF

cat >"$TMP/main.sc" <<'EOF'
use m = include("math_laws.sc");

fn main() -> i32 {
    const r: u8 = m.inc(41);
    if r != 42 { return 1; }
    return 0;
}
EOF

mkdir -p "$TMP/sci" "$TMP/out"

# 1. Build with --require=tested and verify @laws is emitted in math_laws.sci
(cd "$TMP" && "$SAFEC" build --require=tested --strict-c -I "$TMP" \
    --sci-dir "$TMP/sci" --out-dir "$TMP/out" -o "$TMP/out/prog" main.sc)
"$TMP/out/prog"

grep -q '@laws' "$TMP/sci/math_laws.sci" || {
    echo "expected @laws in $TMP/sci/math_laws.sci" >&2
    cat "$TMP/sci/math_laws.sci" >&2
    exit 1
}
grep -q 'inc_id' "$TMP/sci/math_laws.sci" || {
    echo "expected inc_id in $TMP/sci/math_laws.sci" >&2
    cat "$TMP/sci/math_laws.sci" >&2
    exit 1
}

exit 0
