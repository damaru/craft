#!/bin/sh
# Regression tests for the httpd stdlib/proof blockers:
#   - hb09: every unit records the same prelude/laws.craft hash, so a contract
#     in one unit does not fail the program check prelude against another.
#   - hb10: --proof-report/--require=tested does not reject imports of stdlib
#     units whose ordinary functions are outside the user's proved units.
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
CRAFT=${CRAFT:-$ROOT/build/craft}
TIMEOUT=${TIMEOUT:-60}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-httpd-stdlib.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

run() {
    if command -v timeout >/dev/null 2>&1; then
        timeout "$TIMEOUT" "$@"
    else
        "$@"
    fi
}

# --- hb09: contracts in one unit vs prelude hash in another ---------------
mkdir -p "$TMP/hb09/sci" "$TMP/hb09/out"
cat >"$TMP/hb09/a.craft" <<'SC'
pub fn clamped(x: u32, hi: u32) -> u32
    ensures((r) => { return r <= hi; }) by runtime
{
    if x > hi { return hi; }
    return x;
}
SC
cat >"$TMP/hb09/b.craft" <<'SC'
pub fn plain(x: u32) -> u32 { return x + 1; }
SC
cat >"$TMP/hb09/main.craft" <<'SC'
use a = include("a.craft");
use b = include("b.craft");
fn main() -> i32 {
    const x: u32 = a.clamped(5, 10);
    const y: u32 = b.plain(x);
    return y as i32 - 6;
}
SC
( cd "$TMP/hb09" && run "$CRAFT" build --sci-dir "$TMP/hb09/sci" \
    --out-dir "$TMP/hb09/out" main.craft -o "$TMP/hb09/out/prog" )
run "$TMP/hb09/out/prog"

ha=$(sed -n 's/.*(prelude-sha256 "\([0-9a-f]*\)").*/\1/p' "$TMP/hb09/sci/a.crafti")
hb=$(sed -n 's/.*(prelude-sha256 "\([0-9a-f]*\)").*/\1/p' "$TMP/hb09/sci/b.crafti")
hm=$(sed -n 's/.*(prelude-sha256 "\([0-9a-f]*\)").*/\1/p' "$TMP/hb09/sci/main.crafti")
[ -n "$ha" ] && [ "$ha" = "$hb" ] && [ "$ha" = "$hm" ] || {
    echo "hb09: prelude hash missing or differs: a='$ha' b='$hb' main='$hm'" >&2
    exit 1
}
[ "$ha" != "0000000000000000000000000000000000000000000000000000000000000000" ] || {
    echo "hb09: prelude/laws.craft hash was not computed" >&2
    exit 1
}

# --- hb10: stdlib import under --require=tested --proof-report=text -------
mkdir -p "$TMP/hb10/sci" "$TMP/hb10/out"
cat >"$TMP/hb10/repro.craft" <<'SC'
use io = include(std/io.craft);
fn add0(x: u8) -> u8 { return x + 0; }
theorem add0_id(x: u8) -> eq(u8, add0(x), x) by test(all());
fn main() -> i32 { return 0; }
SC
( cd "$TMP/hb10" && run "$CRAFT" build --require=tested \
    --proof-report=text --sci-dir "$TMP/hb10/sci" \
    --out-dir "$TMP/hb10/out" repro.craft -o "$TMP/hb10/out/prog" )
run "$TMP/hb10/out/prog"

exit 0
