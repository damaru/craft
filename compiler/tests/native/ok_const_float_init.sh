#!/bin/sh
# ISS-184: an item-level `const` with a float initialiser.
#
# `const Pi: f64 = 3.5;` was rejected with "E603: a float in compile-time
# code" even though Q119 (language.md §3.2) allows a float constant expression
# to initialise a top-level const or var of float type.  The driver sends every
# top-level const to the compile-time interpreter, and the interpreter has no
# float value (Q46), so the CT stage raised E603 before the type checker or the
# emitter ever saw it.
#
# ct_eval_const now recognises a const whose declared type is f32/f64 and
# validates its initialiser with ct_fold_float - Q119's own folding rule -
# instead of the interpreter.  It records no CtVal (there is none for floats),
# so a float const that reaches the interpreter is still E603 through
# eval_const_def.
#
# The emitted declarations must carry the float constants, compile under gcc
# and clang with -Wpedantic -Werror, and the program must exit 63 (7*10 + 2 -
# 9).  A float initialising a non-float const is still E603.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_const_float_init)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_const_float_init: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_const_float_init: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/cf.craft" <<'SC'
const Pi: f64 = 3.5;
const Half: f32 = 1.0 / 2.0;
const Neg: f64 = -2.25;

fn main() -> i32 {
    var a: i32 = (Pi * 2.0) as i32;
    var b: i32 = (Half * 4.0) as i32;
    var c: i32 = (Neg * 4.0) as i32;
    return a * 10 + b + c;
}
SC

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/cf.craft" -o "$TMP/cf" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/cf.c
if [ -f "$C" ]; then
    if grep -qF 'static const double g_Pi =' "$C"; then
        pass "a float-literal const is emitted as a static const double"
    else
        bad "no 'static const double g_Pi =' in the emitted C"
        grep -n 'g_Pi' "$C" >&2 || true
    fi
    if grep -qF 'static const float g_Half =' "$C"; then
        pass "a float constant expression is emitted at its f32 type"
    else
        bad "no 'static const float g_Half =' in the emitted C"
        grep -n 'g_Half' "$C" >&2 || true
    fi
    if grep -qF 'static const double g_Neg = (-' "$C"; then
        pass "a negated float const keeps its sign"
    else
        bad "no negated 'static const double g_Neg =' in the emitted C"
        grep -n 'g_Neg' "$C" >&2 || true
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
    printf 'SKIP ok_const_float_init: no C compiler on PATH\n'
else
    for cc in $cc_list; do
        rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            -c "$C" -o "$TMP/cf.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
        if [ "$rc" -eq 0 ]; then
            pass "$cc accepts the emitted C under -Wpedantic -Werror"
        else
            bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc.err")"
        fi
    done
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/cf" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 63 ]; then
        pass "program exits 63 (reads the float constants)"
    else
        bad "program exit $rc, wanted 63 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

# A float initialising a non-float const is still compile-time code, so the
# Q119 exception stays exactly on float-typed constants.
cat >"$TMP/bad.craft" <<'SC'
const X: i32 = 3.5;
fn main() -> i32 { return X; }
SC
rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/bad" \
    "$TMP/bad.craft" -o "$TMP/bad" >"$TMP/bad.out" 2>"$TMP/bad.err" || rc=$?
if [ "$rc" -ne 0 ] && grep -qF 'E603' "$TMP/bad.err"; then
    pass "a float initialiser for an i32 const is still E603"
else
    bad "i32 const with float: rc=$rc, said $(tr '\n' ' ' <"$TMP/bad.err")"
fi

exit "$fail"
