#!/bin/sh
# ISS-192: `sizeof` and `alignof` lower to the layout model's number.
#
# `sizeof` had no emitter arm at all: `var n: usize = sizeof(P) + 1;` failed
# with "E600-slice: unsupported construct HX_BINARY", naming the enclosing
# operator because an operator returned NULL on a failed operand without
# recording which operand failed; `var b: [sizeof(P)]i32 = [0, ..];` failed
# with HX_SIZEOF (its array length happened to be folded by the checker).
#
# Two changes.  ex_binary and sub_binary now record the first failing operand
# in cx->err, so the diagnostic names that construct rather than the operator
# around it (a duration literal inside a binary is the probe below, since
# sizeof itself now lowers).  And HX_SIZEOF/HX_ALIGNOF lower to the constant
# the layout model already produces for the type - the same model
# cdecl_types.c and ct/hir_layout.c's szof use - so `sizeof(T)`/`alignof(T)`
# emit `((size_t)N)`.  `sizeof(typeof(x))` works both in a function-local
# initialiser (ISS-167's context) and in an item const, whose typeof operand
# is elaborated during the CT stage.
#
# The emitted constants must compile under gcc and clang with -Wpedantic
# -Werror and the program must exit 84 = 17+16+8+8+12+16+3+4.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_sizeof)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_sizeof: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_sizeof: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/sz.craft" <<'SC'
struct P { x: i32, y: i64 }

const SZ: usize = sizeof(P);
const AL: usize = alignof(P);
const TS: usize = sizeof(typeof(SZ));

fn main() -> i32 {
    var n: usize = sizeof(P) + 1;
    var b: [sizeof(P)]i32 = [0, ..];
    var c: [sizeof(typeof(b)) + 1]i32 = [0, ..];
    var d: usize = alignof(i32) + sizeof(i64);
    var total: i32 = (n as i32) + (SZ as i32) + (AL as i32) + (TS as i32) +
                     (d as i32) + (sizeof(P) as i32);
    b[15] = 3;
    c[64] = 4;
    total = total + b[15] + c[64];
    return total;
}
SC

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/sz.craft" -o "$TMP/sz" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/sz.c
if [ -f "$C" ]; then
    if grep -qE 'g_SZ = \(\(size_t\)16(ull)?\);' "$C"; then
        pass "an item const sizeof(P) lowers to the layout constant"
    else
        bad "no 'g_SZ = ((size_t)16);' in the emitted C"
        grep -n 'g_SZ' "$C" >&2 || true
    fi
    if grep -qE 'g_AL = \(\(size_t\)8(ull)?\);' "$C"; then
        pass "an item const alignof(P) lowers to the layout constant"
    else
        bad "no 'g_AL = ((size_t)8);' in the emitted C"
        grep -n 'g_AL' "$C" >&2 || true
    fi
    if grep -qE 'g_TS = \(\(size_t\)8(ull)?\);' "$C"; then
        pass "sizeof(typeof(x)) lowers in an item const"
    else
        bad "no 'g_TS = ((size_t)8);' in the emitted C"
        grep -n 'g_TS' "$C" >&2 || true
    fi
    if grep -qF 'l_b[16] = { ((int32_t)0) };' "$C"; then
        pass "an array bound of sizeof(P) stays a folded fixed length"
    else
        bad "the sizeof(P) array bound is not 16"
        grep -n 'l_b' "$C" >&2 || true
    fi
    if grep -qF 'l_c[65] = { ((int32_t)0) };' "$C"; then
        pass "sizeof(typeof(local)) folds in an array bound"
    else
        bad "the sizeof(typeof(b)) bound is not 65"
        grep -n 'l_c' "$C" >&2 || true
    fi
    if grep -qE 'l_n = .*\(\(size_t\)16' "$C" &&
        grep -qE 'l_d = .*\(\(size_t\)4' "$C"; then
        pass "sizeof inside a binary expression lowers"
    else
        bad "sizeof inside a binary expression did not lower"
        grep -n 'l_n\|l_d' "$C" >&2 || true
    fi
else
    bad "no generated C at $C"
fi

cc_list=
for cc in gcc clang; do
    if command -v "$cc" >/dev/null 2>&1; then
        cc_list="$cc_list $cc"
    fi
done
if [ -z "$cc_list" ]; then
    printf 'SKIP ok_sizeof: no C compiler on PATH\n'
else
    for cc in $cc_list; do
        rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            -c "$C" -o "$TMP/sz.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
        if [ "$rc" -eq 0 ]; then
            pass "$cc accepts the emitted C under -Wpedantic -Werror"
        else
            bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc.err")"
        fi
    done
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/sz" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 84 ]; then
        pass "program exits 84 (size and alignment agree with the layout)"
    else
        bad "program exit $rc, wanted 84 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

# (a) The diagnostic names the failing operand, not the enclosing operator:
# a duration literal inside a binary has no lowering of its own.
cat >"$TMP/diag.craft" <<'SC'
fn main() -> i32 {
    var n: u64 = 5ms + 1ms;
    return 0;
}
SC
rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/b_diag" \
    "$TMP/diag.craft" -o "$TMP/diag" >"$TMP/diag.out" 2>"$TMP/diag.err" || rc=$?
if [ "$rc" -ne 0 ] && grep -qF 'unsupported construct HX_DURATION' "$TMP/diag.err"; then
    pass "an unsupported binary operand is named (HX_DURATION)"
else
    bad "binary diagnostic: rc=$rc, said $(tr '\n' ' ' <"$TMP/diag.err")"
fi
if grep -qF 'unsupported construct HX_BINARY' "$TMP/diag.err"; then
    bad "the binary operator still names itself instead of its operand"
else
    pass "the binary operator does not hide the failing operand"
fi

# The array-literal path (sub_binary) obeys the same rule.
cat >"$TMP/diag2.craft" <<'SC'
fn main() -> i32 {
    var b: [2]u64 = [5ms + 1ms, 0];
    return 0;
}
SC
rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/b_diag2" \
    "$TMP/diag2.craft" -o "$TMP/diag2" >"$TMP/diag2.out" 2>"$TMP/diag2.err" || rc=$?
if [ "$rc" -ne 0 ] && grep -qF 'unsupported construct HX_DURATION' "$TMP/diag2.err"; then
    pass "sub_binary names the failing operand too"
else
    bad "sub_binary diagnostic: rc=$rc, said $(tr '\n' ' ' <"$TMP/diag2.err")"
fi

exit "$fail"
