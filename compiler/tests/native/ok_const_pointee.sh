#!/bin/sh
# LH-H8: WHERE `const` sits in a declarator.
#
# `const(T)` is a type constructor that only appears as the pointee of a raw
# pointer (E315), so every case here is `ptr(const(X))`.  The qualifier belongs
# to the object X names:
#
#   ptr(const(i32))       -> const int32_t *p        (no star: the base)
#   ptr(const(ptr(S)))    -> sc_S * const *p         (the *pointer* is const)
#   ptr(const([3]i32))    -> const int32_t (*p)[3]   (the elements are const)
#
# TY_CONST used to prepend "const " to the base specifier unconditionally, so
# `ptr(const(ptr(S)))` came out as `const sc_S **p`: a pointer to pointer to
# const S — a different type, which C accepts silently and which lets a caller
# write through the inner pointer the language says is frozen.  The array
# element and the plain pointee were already right; the case pins all three.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_const_pointee)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_const_pointee: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_const_pointee: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/cp.craft" <<'EOF'
struct S { x: i32 }

fn f(p: ptr(const(i32))) -> i32 { return 1; }
fn g(q: ptr(const(ptr(S)))) -> i32 { return 2; }
fn h(r: ptr(const([3]i32))) -> i32 { return 3; }

fn main() -> i32 {
    var a: [3]ptr(const(i32));
    var s: ptr(const([3]i32));
    var t: [2]ptr(const(ptr(S)));
    return f(a[0]) + h(s) + g(t[0]);
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/cp.craft" -o "$TMP/cp" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "craft build exits 0"
else
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
fi

check_decl() { # check_decl WANT DESCRIPTION
    if grep -qF -- "$1" "$TMP/build/cp.c"; then
        pass "$2"
    else
        bad "emitted C has no '$1'"
        grep -n 'const' "$TMP/build/cp.c" >&2 || true
    fi
}

if [ -f "$TMP/build/cp.c" ]; then
    check_decl 'const int32_t *p_p' 'a pointer to const i32 is `const int32_t *p`'
    check_decl '* const *p_q' 'a pointer to a const pointer is `sc_S * const *p`'
    check_decl 'const int32_t (*p_r)[3]' 'a pointer to an array of const is `const int32_t (*p)[3]`'
    if grep -qE 'const [a-zA-Z_0-9]+ \*\*p_q' "$TMP/build/cp.c"; then
        bad 'the inner pointer is still qualified through the base specifier'
    else
        pass 'no `const T **` for a pointer to a const pointer'
    fi
    check_decl 'const int32_t *l_a[3]' 'an array of pointers to const keeps the qualifier on the base'
    check_decl 'sc_T1S * const *l_t[2]' 'a local of that type is spelled the same way (with the mangled tag)'
else
    bad "no generated C at $TMP/build/cp.c"
fi

if [ -x "$TMP/cp" ]; then
    rc=0
    sc_cmd 30 "$TMP/cp" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 6 ]; then
        pass "program exits 6"
    else
        bad "program exit $rc: $(tr '\n' ' ' <"$TMP/run.err")"
    fi
else
    bad "no executable at $TMP/cp"
fi

exit "$fail"
