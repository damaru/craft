#!/bin/sh
# Emitted C for a reducible function uses structured if/for and no switch/goto
# CFG or redundant wide casts for usize arithmetic.
set -eu
. "$(dirname "$0")/lib.sh"

SC=$(sc_craft)
sc_need_craft
D=$(sc_scratch structured-emit)
sc_trap_rm "$D"

SRC=$D/structured.craft
cat >"$SRC" <<'SC'
pub fn work(n: usize, a: usize, b: usize) -> usize {
    var s: usize = 0;
    var i: usize = 0;
    while i < n {
        if i < a || i > b {
            s = s + i;
        } else {
            s = s + 1;
        }
        i = i + 1;
    }
    return s;
}
fn main() -> i32 { return 0; }
SC

mkdir -p "$D/out"
sc_cmd "$SC_TIMEOUT" "$SC" --out-dir "$D/out" compile "$SRC" \
    >"$D/stdout" 2>"$D/stderr" || {
    printf 'FAIL structured-emit: compile failed: %s\n' "$(cat "$D/stderr")" >&2
    exit 1
}
C=$D/out/structured.c
[ -s "$C" ] || { printf 'FAIL structured-emit: no generated C\n' >&2; exit 1; }

fail() { printf 'FAIL structured-emit: %s\n' "$*" >&2; exit 1; }
grep -q 'for (;' "$C" || fail "loop was not emitted as a for"
grep -q 'if (' "$C" || fail "branch was not emitted as an if"
grep -q 'i++' "$C" || fail "loop increment was not specialized"
if grep -q 'switch ((int)' "$C" || grep -q 'goto sc_bb' "$C"; then
    fail "structured function still contains switch/goto CFG"
fi
grep -q '(s) + (i)' "$C" || fail "usize add not simplified"
if grep -q '(uint64_t)((uint64_t)' "$C" || grep -q '(uint64_t)(s)' "$C"; then
    fail "redundant wide cast remains for usize"
fi
if grep -q 'size_t s = {0};' "$C"; then
    fail "entry-assigned local kept a zero initializer"
fi
