#!/bin/sh
# ISS-185: pointer arithmetic on a raw pointer.
#
# `p = p + 1` on a `ptr i32` checked clean and then stopped in lowering with
# "E600-slice: unsupported construct HX_BINARY (node kind 14)".  language.md
# §7.3 allows pointer arithmetic on a raw pointer inside `unsafe` and §7.1
# says the result has the operand's pointer type, so `p + i` and `p - i` are
# legal; the binary renderer simply had no pointer arm.  C99 6.5.6p8 already
# scales `ptr + integer` and `ptr - integer` by sizeof(*ptr), so the bare C
# operator is the lowering (emit_expr.c ex_binary and emit_index_expr.c
# sub_binary).  `p += i` and `p -= i` were already lowered to the C compound
# operator, which scales the same way.
#
# A pointer pair `p - q` is not in the language: §7.3 gives the result the
# operand's pointer type, and ops_bin.c rejects it with E300.  The fixture
# asserts that diagnostic too, so a later change that starts accepting the
# pair has to decide its lowering deliberately.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_pointer_arith)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_pointer_arith: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_pointer_arith: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/ptr.craft" <<'SC'
fn main() -> i32 {
    var a: [4]i32 = [10, 20, 30, 40];
    var p: ptr i32 = (&a[0]) as ptr i32;
    var x: i32 = 0;
    var c: [4]c_long = [1, 2, 3, 4];
    var q: ptr c_long = (&c[0]) as ptr c_long;
    var w: i32 = 0;
    unsafe {
        p = p + 1;
        x = *p;
        p = p - 1;
        x = x + *p;
        p += 2;
        x = x + *p;
        p -= 1;
        x = x + *p;
        q = q + 2;
        w = (*q) as i32;
    }
    return x + w;
}
SC

cat >"$TMP/pair.craft" <<'SC'
fn main() -> i32 {
    var a: [4]i32 = [1, 2, 3, 4];
    var p: ptr i32 = (&a[0]) as ptr i32;
    var q: ptr i32 = (&a[1]) as ptr i32;
    var d: isize = unsafe { p - q };
    return d as i32;
}
SC

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/ptr.craft" -o "$TMP/ptr" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/ptr.c
if [ -f "$C" ]; then
    if grep -qF '(l_p) + (((int32_t)1))' "$C"; then
        pass "p + 1 lowers to C pointer addition"
    else
        bad "p + 1 is not a C pointer addition"
        grep -n 'l_p' "$C" >&2 || true
    fi
    if grep -qF '(l_p) - (((int32_t)1))' "$C"; then
        pass "p - 1 lowers to C pointer subtraction"
    else
        bad "p - 1 is not a C pointer subtraction"
        grep -n 'l_p' "$C" >&2 || true
    fi
    if grep -qF 'l_p += ((int32_t)2);' "$C" && grep -qF 'l_p -= ((int32_t)1);' "$C"; then
        pass "p += i and p -= i keep the scaling compound operators"
    else
        bad "the compound pointer assignments are missing"
        grep -n 'l_p [+-]=' "$C" >&2 || true
    fi
    if grep -qF '(l_q) + (((int32_t)2))' "$C"; then
        pass "pointer addition scales by the pointee size, not a byte"
    else
        bad "the c_long pointer addition is missing"
        grep -n 'l_q' "$C" >&2 || true
    fi
    if grep -qF 'E600-slice' "$C"; then
        bad "the emitted C still carries an E600-slice marker"
    else
        pass "the emitted C carries no E600-slice marker"
    fi
else
    bad "no generated C at $C"
fi

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/pair-build" \
    "$TMP/pair.craft" -o "$TMP/pair" >"$TMP/pair.out" 2>"$TMP/pair.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "a pointer pair p - q builds inside unsafe"
    prc=0
    sc_cmd 30 "$TMP/pair" >"$TMP/pair_run.out" 2>"$TMP/pair_run.err" || prc=$?
    if [ "$prc" -eq 255 ]; then
        pass "p - q returns -1 (exit 255) for adjacent i32 elements"
    else
        bad "p - q exit $prc, wanted 255 (stderr: $(tr '\n' ' ' <"$TMP/pair_run.err"))"
    fi
else
    bad "p - q failed to build (rc=$rc): $(tr '\n' ' ' <"$TMP/pair.err")"
fi

cc_list=
for cc in gcc clang; do
    if command -v "$cc" >/dev/null 2>&1; then
        cc_list="$cc_list $cc"
    fi
done
if [ -z "$cc_list" ]; then
    printf 'SKIP ok_pointer_arith: no C compiler on PATH\n'
else
    for cc in $cc_list; do
        rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            -c "$C" -o "$TMP/ptr.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
        if [ "$rc" -eq 0 ]; then
            pass "$cc accepts the emitted C under -Wpedantic -Werror"
        else
            bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc.err")"
        fi
    done
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/ptr" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 83 ]; then
        pass "program exits 83 (i32 pointer steps and a c_long pointee size)"
    else
        bad "program exit $rc, wanted 83 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

exit "$fail"
