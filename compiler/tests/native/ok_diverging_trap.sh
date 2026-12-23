#!/bin/sh
# ISS-191: a diverging call is legal where a value is expected, and the C it
# lowers to must exist.
#
# `fn main() -> i32 { trap("boom"); }` checked clean (ISS-175, §8.2: a
# diverging call ends a value path) and then failed in the C compiler with
# "implicit declaration of function `sc_F4trap`".  `trap` and `unreachable` are
# prelude declarations with no body, so they have no C symbol of their own; the
# generic call path mangled the name like any other Craft function.  The
# lowering must reach the libcraft trap routine of §14.4 instead, with the
# call's argument and at the call site's source position.
#
# A value position needs more than that: the C call has no result, so the place
# that expects one gets a comma expression whose right operand is a zero of the
# expected type (a compound literal for an aggregate).  The same shape covers a
# call of a function declared `diverges`, which also returns void in C -- and
# such a function could not even be defined before, because the marker stands
# in place of `-> R` and the emitter insisted on spelling a result type.
#
# The fixture covers a trap as a statement, a diverging `const` initialiser, a
# diverging `if` branch of struct type, a `diverges` function called as a value
# and as a statement, and `unreachable()` as a value tail; it checks the
# emitted C names the runtime routine (and never a mangled `sc_F4trap`), that
# each call site's own source position is the one reported, that gcc and clang
# accept the C under -Wpedantic -Werror, and that the program runs: exit
# 14 = 7 + 4 + 3.  A second program traps at run time and must abort with its
# own message.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_diverging_trap)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_diverging_trap: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_diverging_trap: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/div.craft" <<'SC'
struct S { a: i32, b: i32 }

fn fatal() diverges { trap("fatal path"); }

fn pick(b: bool) -> i32 {
    const x: i32 = if b { 7 } else { trap("boom") };
    return x;
}

fn pick_s(b: bool) -> i32 {
    var s: S = if b { S { a: 4, b: 2 } } else { unreachable() };
    return s.a;
}

fn pick_d(b: bool) -> i32 {
    return if b { 3 } else { fatal() };
}

fn last(b: bool) -> i32 {
    if b { fatal(); }
    unreachable()
}

/* ISS-191: `return trap(..)` / `return unreachable()` are value paths too
   (§8.2).  The operand is stamped with the result type, so the C `return`
   carries the placeholder value rather than a void call. */
fn ret_trap() -> i32 { return trap("ret trap"); }

fn ret_unreach() -> i32 { return unreachable(); }

fn main() -> i32 {
    var n: i32 = pick(true) + pick_s(true) + pick_d(true);
    if n < 0 { n = last(n > 0); }
    if n < 0 { n = ret_trap() + ret_unreach(); }
    return n;
}
SC

# The reproducer itself: `check` accepted it and `build` did not.
cat >"$TMP/stmt.craft" <<'SC'
fn main() -> i32 { trap("boom"); }
SC

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" check "$TMP/stmt.craft" >"$TMP/check.out" 2>"$TMP/check.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "craft check accepts a trap tail (section 8.2)"
else
    bad "craft check exited $rc: $(tr '\n' ' ' <"$TMP/check.err")"
fi

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/div.craft" -o "$TMP/div" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/div.c
if [ -f "$C" ]; then
    if grep -qE 'sc_F[0-9]+(trap|unreachable)' "$C"; then
        bad "a trap is emitted under a mangled Craft name"
        grep -nE 'sc_F[0-9]+(trap|unreachable)' "$C" >&2 || true
    else
        pass "no trap is emitted under a mangled Craft name"
    fi
    if grep -qF '3u, 27u, SC_TRAP_UNREACHABLE, sc_cstr(sc_str_from_c("fatal path"))' "$C"; then
        pass "trap(msg) is the libcraft call, with its message and position"
    else
        bad "trap(msg) is not emitted as sc_trap_op with its message and position"
        grep -n 'sc_trap_op\|sc_trap(' "$C" >&2 || true
    fi
    if grep -qF '6u, 42u, SC_TRAP_UNREACHABLE, sc_cstr(sc_str_from_c("boom"))' "$C"; then
        pass "a trap in a const initialiser keeps its own position"
    else
        bad "the const initialiser trap has the wrong form or position"
        grep -n 'sc_trap_op' "$C" >&2 || true
    fi
    if grep -qF '11u, 60u, SC_TRAP_UNREACHABLE), ((sc_T1S){0}))' "$C"; then
        pass "an aggregate value path gets a value of its own type"
    else
        bad "the struct-typed diverging branch has no value of its type"
        grep -n 'sc_T1S){0}' "$C" >&2 || true
    fi
    if grep -qF '(sc_F5fatal(), 0)' "$C"; then
        pass "a diverging call in a value position gets a placeholder value"
    else
        bad "a diverging call in a value position has no placeholder value"
        grep -n 'sc_F5fatal' "$C" >&2 || true
    fi
    if grep -qF 'void sc_F5fatal(void) {' "$C"; then
        pass "a diverges function is defined returning void"
    else
        bad "a diverges function is not defined returning void"
        grep -n 'fatal' "$C" >&2 || true
    fi
    if grep -qF 'return (sc_trap("' "$C" && grep -qF '21u, 16u, SC_TRAP_UNREACHABLE), 0);' "$C"; then
        pass "unreachable() as a value tail returns the placeholder"
    else
        bad "unreachable() as a value tail is not a returned placeholder"
        grep -n '21u' "$C" >&2 || true
    fi
    if grep -qE 'return \(sc_trap_op\("[^"]*", 27u, [0-9]+u, SC_TRAP_UNREACHABLE, sc_cstr\(sc_str_from_c\("ret trap"\)\), 0, sc_val_u\(0\), sc_val_u\(0\)\), 0\);' "$C" &&
        grep -qE 'return \(sc_trap\("[^"]*", 29u, [0-9]+u, SC_TRAP_UNREACHABLE\), 0\);' "$C"; then
        pass "a returned diverging call carries the placeholder value"
    else
        bad "a returned diverging call is not a placeholder value"
        grep -n 'ret_trap\|ret_unreach\|return (sc_trap' "$C" >&2 || true
        grep -nE 'return sc_trap' "$C" >&2 || true
    fi
else
    bad "no generated C at $C"
fi

# The emitted C must implement C99, so compile it with both C compilers under
# -Wpedantic -Werror rather than trusting `craft build`, which does not use
# -Werror.  #pragma STDC FP_CONTRACT is accepted by gcc with a warning, so that
# one pragma warning is masked exactly as `craft build` masks it.
cc_list=
for cc in gcc clang; do
    if command -v "$cc" >/dev/null 2>&1; then
        cc_list="$cc_list $cc"
    fi
done
if [ -z "$cc_list" ]; then
    printf 'SKIP ok_diverging_trap: no C compiler on PATH\n'
else
    for cc in $cc_list; do
        rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            -c "$C" -o "$TMP/div.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
        if [ "$rc" -eq 0 ]; then
            pass "$cc accepts the emitted C under -Wpedantic -Werror"
        else
            bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc.err")"
        fi
    done
fi

# A trap that does run must abort and report its own message, which is what the
# sc_cstr conversion of the argument is for.
rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/build2" \
    "$TMP/stmt.craft" -o "$TMP/stmt" >"$TMP/build2.out" 2>"$TMP/build2.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build of the trap program exited $rc: $(tr '\n' ' ' <"$TMP/build2.err")"
else
    rc=0
    sc_cmd "$SC_TIMEOUT" "$TMP/stmt" >"$TMP/stmt.out" 2>"$TMP/stmt.err" || rc=$?
    if [ "$rc" -eq 0 ]; then
        bad "the trapping program exited 0 instead of trapping"
    elif grep -qF 'boom' "$TMP/stmt.err"; then
        pass "the trap aborts and reports its message (exit $rc)"
    else
        bad "the trap did not report its message: $(tr '\n' ' ' <"$TMP/stmt.err")"
    fi
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/div" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 14 ]; then
        pass "program exits 14 (live path of every value form)"
    else
        bad "program exit $rc, wanted 14 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

exit "$fail"
