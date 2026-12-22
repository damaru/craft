#!/bin/sh
# ISS-166: any file-scope pointer item.
#
# `var p: ptr i32 = (&i) as ptr i32;` was rejected with "global initialiser of
# 'p' is not lowerable", and so were `var p: ptr i32 = null;` and a struct
# global with a pointer field.  A file-scope `() -> void` fn-pointer lowered,
# so the gap was not "pointers at file scope" as such: the dispatcher had no
# arm for the two shapes a pointer initialiser is built from -- the
# `HK_BORROW_CORE` the typer makes for `&place`, and the `CO_NULL` coercion
# `null` arrives as -- while the one constructor it did know, `CO_FN_LIT`,
# carried the fn-pointer case.  Both arms are now in the dispatcher: a borrow
# is `(&(place))`, a deref `(*(p))`, a temporary its operand, and a null
# coercion is `0` rather than its operand, because `((int32_t)0)` is not a
# null pointer constant.
#
# Since a borrow of a global is an address constant (C99 6.6p9) the result is
# a valid file-scope initialiser.  The fixture keeps a scalar pointer, a null,
# a struct with a pointer field and a fn pointer at file scope, checks each
# emitted initialiser, compiles the C under -Wpedantic -Werror, and the
# program reads back through both pointers: exit 19 = 5 + 5 + 4 + 5.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_ptr_global)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_global_pointer: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_global_pointer: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/pg.craft" <<'EOF'
struct S { p: ptr i32, n: i32 }

fn noop() -> void { }

// `i` is a `const`: borrowing a `var` global is itself unsafe (§6.4, E401),
// and a file-scope initialiser cannot sit in an `unsafe` block.  The address
// of a `const` global is the same address constant.
const i: i32 = 5;
var p: ptr i32 = (&i) as ptr i32;
var q: ptr i32 = null;
var s: S = S { p: (&i) as ptr i32, n: 4 };
var f: () -> void = noop;

fn main() -> i32 {
    var z: bool = false;
    var sum: i32 = 0;
    // Reading the globals `q`, `f`, `p`, `s` and the pointee of `p` is unsafe
    // (§6.4, §12.3).
    unsafe {
        z = q == null;
        f();
        sum = *p + *s.p + s.n + i;
    }
    if z { return sum; }
    return 1;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/pg.craft" -o "$TMP/pg" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/pg.c
if [ -f "$C" ]; then
    if grep -qF 'g_p = ((int32_t *)((&(g_i))));' "$C"; then
        pass "a scalar pointer global holds the address of a global"
    else
        bad "no address constant for the pointer global"
        grep -n 'g_p' "$C" >&2 || true
    fi
    if grep -qF 'g_q = 0;' "$C"; then
        pass "a null pointer global is a null pointer constant"
    else
        bad "no null pointer constant for the null global"
        grep -n 'g_q' "$C" >&2 || true
    fi
    if grep -qF 'g_s = { .p = ((int32_t *)((&(g_i)))), .n = 4 };' "$C"; then
        pass "a struct global with a pointer field is a brace initialiser"
    else
        bad "the struct global with a pointer field is not emitted as expected"
        grep -n 'g_s' "$C" >&2 || true
    fi
    if grep -qE '^static void \(\*g_f\)\(void\) = sc_F[0-9]+noop;$' "$C"; then
        pass "a fn-pointer global still lowers"
    else
        bad "the fn-pointer global regressed"
        grep -n 'g_f' "$C" >&2 || true
    fi
    cc=${CC:-cc}
    rc=0
    sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
        -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
        -c "$C" -o "$TMP/pg.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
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
    sc_cmd 30 "$TMP/pg" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 19 ]; then
        pass "program exits 19 (reads 5 through both pointers)"
    else
        bad "program exit $rc, wanted 19 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

exit "$fail"
