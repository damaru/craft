#!/bin/sh
# ISS-216: raw pointers do not auto-dereference.
#
# Field access and method calls through a raw pointer require an explicit `*`
# (`(*p).f`), and `p[i]` is the built-in raw-pointer index `*(p + i)`, allowed
# only inside `unsafe`.  This fixture builds and runs a program that uses both
# forms for reading and writing, checks the lowered C renders `(*p).f` as a
# member access on the dereference and `p[i]` / `p[i].f` as a C subscript
# (no bounds helper), compiles the emitted C with gcc and clang under
# -Wpedantic -Werror, and runs it.  The program exits
# 83 = (2 + 2 + 40) + (2 + 5) + 32.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_raw_ptr_deref)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_raw_ptr_deref: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_raw_ptr_deref: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/raw.craft" <<'SC'
struct S { x: i32, y: i32 }

fn bump(p: ptr(S)) -> void {
    unsafe {
        (*p).x = (*p).x + 1;
        p[1].y = 40;
    }
}

fn main() -> i32 {
    var a: [2]S = [S { x: 1, y: 2 }, S { x: 3, y: 4 }];
    var nums: [3]i32 = [10, 20, 30];
    var p: ptr(S) = (&a[0]) as ptr(S);
    var q: ptr(i32) = (&nums[0]) as ptr(i32);
    bump(p);
    var v: i32 = unsafe { (*p).x + p[0].x + p[1].y };
    unsafe {
        q[1] = 5;
        p[0].y = p[0].y + q[1];
        q[2] += 2;
    }
    return v + a[0].y + nums[2];
}
SC

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/raw.craft" -o "$TMP/raw" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/raw.c
if [ -f "$C" ]; then
    if grep -qF '((*(l_p))).x' "$C"; then
        pass "an explicit raw deref field lowers as a member of the dereference"
    else
        bad "no explicit raw deref member in the emitted C"
        grep -n 'l_p' "$C" >&2 || true
    fi
    if grep -qF '((l_p)[((int32_t)1)])' "$C"; then
        pass "p[i] lowers to a plain C subscript on the pointer"
    else
        bad "no pointer subscript in the emitted C"
        grep -n 'l_p' "$C" >&2 || true
    fi
    if grep -qF '(((l_p)[((int32_t)1)])).y' "$C"; then
        pass "p[i].f is a field of the indexed pointer element"
    else
        bad "no field of an indexed pointer element in the emitted C"
        grep -n 'l_p' "$C" >&2 || true
    fi
    if grep -qF '((l_q)[((int32_t)1)])' "$C"; then
        pass "a raw pointer element write lowers through the same subscript"
    else
        bad "no pointer element write in the emitted C"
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

cc_list=
for cc in gcc clang; do
    if command -v "$cc" >/dev/null 2>&1; then
        cc_list="$cc_list $cc"
    fi
done
if [ -z "$cc_list" ]; then
    printf 'SKIP ok_raw_ptr_deref: no C compiler on PATH\n'
else
    for cc in $cc_list; do
        rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            -c "$C" -o "$TMP/raw.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
        if [ "$rc" -eq 0 ]; then
            pass "$cc accepts the emitted C under -Wpedantic -Werror"
        else
            bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc.err")"
        fi
    done
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/raw" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 83 ]; then
        pass "program exits 83 (explicit deref and raw indexing reads and writes)"
    else
        bad "program exit $rc, wanted 83 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

exit "$fail"
