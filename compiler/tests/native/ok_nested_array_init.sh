#!/bin/sh
# ISS-168: a nested array literal in a *local* declaration initialiser.
#
# `var a: [2][2]i32 = [[1, 2], [3, 4]];` passed `craft check` and then failed
# in the C compiler: "array initialized from non-constant array expression".
# emit_agg_init already wrote the brace list a declaration needs, but it
# rendered each element with the expression form, so the inner `[1, 2]` came
# out as a compound literal, `{ ((int32_t [2]){ 1, 2 }), ... }`.  C99 6.7.9p2
# initialises an array element of array type from a brace-enclosed list, not
# from an array expression.
#
# This is ISS-164's shape (9daf619) reached through the local path: the
# renderers now read EmitCx.static_init in initialiser position, and
# emit_agg_init sets it for the local declaration.  sub_init/render_init clear
# it below an ordinary operand, so the flag never turns a struct literal in a
# call argument into a bare brace list.
#
# The fixture nests two and three levels of array, an array inside a tuple and
# an array of structs, checks each declaration was emitted as a brace list with
# no compound literal, compiles the emitted C with gcc and clang under
# -Wpedantic -Werror (the failure is a C constraint, so only the C compiler
# sees it) and runs it: exit 30 = 1 + 4 + 6 + 8 + 4 + 7.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_nested_array)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_nested_array_init: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_nested_array_init: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/nest.craft" <<'SC'
struct P { x: i32, y: i32 }

fn main() -> i32 {
    var a: [2][2]i32 = [[1, 2], [3, 4]];
    var b: [2][2][2]i32 = [[[1, 2], [3, 4]], [[5, 6], [7, 8]]];
    var t: ([2]i32, i32) = ([9, 8], 7);
    var s: [2]P = [P { x: 1, y: 2 }, P { x: 3, y: 4 }];
    return a[0][0] + a[1][1] + b[1][0][1] + t.0[1] + s[1].y + t.1;
}
SC

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/nest.craft" -o "$TMP/nest" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/nest.c
if [ -f "$C" ]; then
    if grep -qF 'int32_t l_a[2][2] = { { ((int32_t)1), ((int32_t)2) }, { ((int32_t)3), ((int32_t)4) } };' "$C"; then
        pass "a two-level array literal is a nested brace list"
    else
        bad "the two-level array literal is not a nested brace list"
        grep -n 'l_a' "$C" >&2 || true
    fi
    if grep -qE 'int32_t l_b\[2\]\[2\]\[2\] = \{ \{ \{ ' "$C"; then
        pass "a three-level array literal is a nested brace list"
    else
        bad "the three-level array literal is not a nested brace list"
        grep -n 'l_b' "$C" >&2 || true
    fi
    if grep -qF 'l_t = { .f0 = { ((int32_t)9), ((int32_t)8) }, .f1 = ((int32_t)7) };' "$C"; then
        pass "an array element of a tuple literal is a brace list"
    else
        bad "the tuple literal's array element is not a brace list"
        grep -n 'l_t' "$C" >&2 || true
    fi
    if grep -qF 'l_s[2] = { { .x = 1, .y = 2 }, { .x = 3, .y = 4 } };' "$C"; then
        pass "an array of struct literals is a nested brace list"
    else
        bad "the array of struct literals is not a nested brace list"
        grep -n 'l_s' "$C" >&2 || true
    fi
    if grep -qE '^ *[a-z_0-9]+ l_[a-z]+.*\(\(int32_t \[[0-9]+\]\)\{' "$C"; then
        bad "an array-typed element is still a compound literal"
    else
        pass "no array element is spelled as a compound literal"
    fi
else
    bad "no generated C at $C"
fi

# The emitted C must implement the C constraint that caught this, so compile it
# with both C compilers under -Wpedantic -Werror rather than trusting the
# build.  #pragma STDC FP_CONTRACT is accepted by gcc with a warning, so the
# one pragma warning is masked exactly as `craft build` masks it.
cc_list=
for cc in gcc clang; do
    if command -v "$cc" >/dev/null 2>&1; then
        cc_list="$cc_list $cc"
    fi
done
if [ -z "$cc_list" ]; then
    printf 'SKIP ok_nested_array_init: no C compiler on PATH\n'
else
    for cc in $cc_list; do
        rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            -c "$C" -o "$TMP/nest.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
        if [ "$rc" -eq 0 ]; then
            pass "$cc accepts the emitted C under -Wpedantic -Werror"
        else
            bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc.err")"
        fi
    done
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/nest" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 30 ]; then
        pass "program exits 30 (reads every nested element)"
    else
        bad "program exit $rc, wanted 30 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

exit "$fail"
