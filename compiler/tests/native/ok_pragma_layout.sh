#!/bin/sh
# Aggregate pragmas: `pragma(packed)` and `pragma(align(N))` build and run.
#
# Every aggregate this compiler emits carries `sc_layout_chk_N` typedefs that
# assert the size, alignment and field offsets the layout model predicts
# against what the C compiler measures for the emitted struct.  A pragma
# changes that layout, so both sides have to see it.
#
# This is also the regression test for a SEGV: `craft build` crashed with
#
#   SEGV src/lower/view.h lv_ty_kind <- scan_type emit_foreign.c:130
#        <- scan_fn:286 <- emit_foreign_includes:300
#
# on *any* struct with `pragma(align(N))`, so no aggregate-pragma fixture could
# be built at all.  The include scan asked `lv_fn_body` whether an item was a
# function; `as.fn.body` is a union member that lands on `as.agg.align` for a
# struct, so `pragma(align(N))` (a non-zero align) made the struct look like a
# function with a body, and the scan read a HirScope* as an HirTy (address 8).
# lv_fn_body/lv_fn_result now check the def kind first.
#
# The `when` conditions are the compile-time layout (src/ct/hir_layout.c); the
# program only builds if the C side agrees, and only exits 42 if the
# compile-time values match too.
#
#   pragma(packed)  struct P { a: u8, b: i32, c: u8 }   size 6,  align 1, b at 1
#   pragma(align(32)) struct A { x: i32 }              size 32, align 32
#   pragma(align(16)) union U { a: i32, b: f64 }       size 16, align 16
#   pragma(packed)  union PU { a: i32, b: f64 }        size 8,  align 1
#
# The unions are a second model/emitter disagreement found while fixing the
# contract: the emitter writes `__attribute__((packed/aligned(N)))` on a union
# exactly as on a struct, but layout_type.c applied the attribute only on the
# struct path, so an aligned union was modelled as 8/8 and its own layout
# assertion rejected the C that was written for it.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_pragma_layout)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_pragma_layout: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_pragma_layout: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/pragma.craft" <<'EOF'
pragma(packed)
struct P { a: u8, b: i32, c: u8 }

pragma(align(32))
struct A { x: i32 }

pragma(align(16))
union U { a: i32, b: f64 }

pragma(packed)
union PU { a: i32, b: f64 }

fn packed_ok() -> i32 {
    when (sizeof(P) == 6) { return 1; }
    return 0;
}

fn aligned_ok() -> i32 {
    when (sizeof(A) == 32) { return 1; }
    return 0;
}

fn union_ok() -> i32 {
    when (sizeof(U) == 16) { return 1; }
    return 0;
}

fn packed_union_ok() -> i32 {
    when (sizeof(PU) == 8) { return 1; }
    return 0;
}

fn main() -> i32 {
    var p: P;
    p.a = 1;
    p.b = 38;
    p.c = 3;
    var a: A;
    a.x = 0;
    var u: U;
    u.a = 0;
    if packed_ok() == 1 && aligned_ok() == 1 && union_ok() == 1 &&
        packed_union_ok() == 1 {
        return (p.a as i32) + p.b + (p.c as i32) + a.x + u.a;
    }
    return 99;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/pragma.craft" -o "$TMP/pragma" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "craft build exits 0 for pragma(packed) and pragma(align(32))"
else
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
fi

if [ -f "$TMP/build/pragma.c" ]; then
    if grep -q '__attribute__((packed))' "$TMP/build/pragma.c"; then
        pass "the packed struct carries __attribute__((packed))"
    else
        bad "no packed attribute in the emitted C"
    fi
    if grep -q 'sizeof(sc_T1U) == 16' "$TMP/build/pragma.c" &&
        grep -q 'SC_ALIGNOF(sc_T1U) == 16' "$TMP/build/pragma.c"; then
        pass "the aligned union is asserted at 16 bytes and alignment 16"
    else
        bad "no 16/16 layout assertion for the aligned union"
    fi
    if grep -q 'SC_ALIGNOF(sc_T2PU) == 1' "$TMP/build/pragma.c"; then
        pass "the packed union is asserted at alignment 1"
    else
        bad "no alignment-1 assertion for the packed union"
    fi
    if grep -q '__attribute__((aligned(32)))' "$TMP/build/pragma.c"; then
        pass "the aligned struct carries __attribute__((aligned(32)))"
    else
        bad "no aligned(32) attribute in the emitted C"
    fi
    if grep -q 'offsetof(sc_T1P, b) == 1' "$TMP/build/pragma.c"; then
        pass "the packed struct's b field is asserted at offset 1"
    else
        bad "no packed offset assertion for b"
    fi
else
    bad "no generated C at $TMP/build/pragma.c"
fi

if [ -x "$TMP/pragma" ]; then
    rc=0
    sc_cmd 30 "$TMP/pragma" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 42 ]; then
        pass "program exits 42: packed fields read back and both sizes match"
    else
        bad "program exit $rc, wanted 42 (stdout: $(tr '\n' ' ' <"$TMP/run.out"))"
    fi
else
    bad "no executable at $TMP/pragma"
fi

exit "$fail"
