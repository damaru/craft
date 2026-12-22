#!/bin/sh
# ISS-165: a file-scope array whose elements are pointer values.
#
# `var a: [2]ptr i32 = [(&i) as ptr i32, (&i) as ptr i32];` was rejected with
# "global initialiser of 'a' is not lowerable", while the same array with
# integer elements lowered fine.  The array's brace list is rendered element
# by element by the literal renderer in emit_index_expr.c, and that renderer
# was narrower than the expression dispatcher: it claimed neither the
# construct the typer builds for a borrow (`HK_BORROW_CORE`, the shape under
# the `as ptr i32` cast) nor the `CO_NULL` coercion `null` reaches the emitter
# as.  Both now have a spelling there -- `(&(place))` and `0` -- so an element
# that is a pointer value lowers like any other element.
#
# The fixture puts an array of `&i` and an array of `null` at file scope,
# checks the emitted initialisers, compiles them under -Wpedantic -Werror,
# and the program compares the elements pairwise: both pair up equal, so it
# must exit 0.  A `0` spelled `((int32_t)0)` would stop being a null pointer
# constant, which is why the null element is checked for the bare `0`.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_ptr_array_global)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_global_ptr_array: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_global_ptr_array: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/pa.craft" <<'EOF'
// `i` is a `const`: borrowing a `var` global is itself unsafe (§6.4, E401),
// and a file-scope initialiser cannot sit in an `unsafe` block.
const i: i32 = 5;
var a: [2]ptr i32 = [(&i) as ptr i32, (&i) as ptr i32];
var n: [2]ptr i32 = [null, null];

fn main() -> i32 {
    var eq: bool = false;
    unsafe { eq = a[0] == a[1] && n[0] == n[1]; }   // reading `a`/`n` (§6.4)
    if eq { return 0; }
    return 1;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/pa.craft" -o "$TMP/pa" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/pa.c
if [ -f "$C" ]; then
    if grep -qF 'g_a[2] = { ((int32_t *)((&(g_i)))), ((int32_t *)((&(g_i)))) };' "$C"; then
        pass "an element that borrows a global lowers to an address constant"
    else
        bad "the array of borrows is not emitted as expected"
        grep -n 'g_a' "$C" >&2 || true
    fi
    if grep -qF 'g_n[2] = { 0, 0 };' "$C"; then
        pass "a null element is a null pointer constant"
    else
        bad "the array of nulls is not emitted as expected"
        grep -n 'g_n' "$C" >&2 || true
    fi
    cc=${CC:-cc}
    rc=0
    sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
        -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
        -c "$C" -o "$TMP/pa.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
    if [ "$rc" -eq 0 ]; then
        pass "$cc accepts the emitted C under -Wpedantic -Werror"
    else
        bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc.err")"
    fi
else
    bad "no generated C at $C"
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/pa" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 0 ]; then
        pass "program exits 0 (both elements of each array are equal pointers)"
    else
        bad "program exit $rc, wanted 0 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

exit "$fail"
