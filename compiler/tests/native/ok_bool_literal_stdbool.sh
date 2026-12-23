#!/bin/sh
# ISS-195: a `true`/`false` literal in the generated C needs <stdbool.h>.
#
# ISS-157 (ok_bool_stdbool) taught ctype.c to ask for the header when the
# `bool` *type* is printed.  A literal never prints the type: `if false { }`
# reaches the C compiler as `if (false)` with no header at all, so `craft
# check` passed and `craft build` failed with "'false' undeclared".  Every
# place the emitter writes the literal now asks for the header itself --
# emit_expr.c, emit_index_expr.c and emit_struct_expr.c for HX_BOOL, and
# emit_flow.c for the `true` condition it synthesises for loop conditions -- so a
# program that never mentions `bool` and never writes a bool literal still
# does not include <stdbool.h>.
#
# The shapes checked here are the ones a literal can reach the C text
# through: a condition, `!t` on a bool (an operator yielding bool without
# spelling it), a `match` on a bool scrutinee (whose arms compare against
# `true`/`false`), a bool literal cast into an i32 (`true as i32`, a
# non-bool context), and the `while true` spelling.  The
# emitted C is compiled by gcc and clang under -Wpedantic -Werror and then
# run, because only the C compiler sees the missing header.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_bool_literal)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_bool_literal_stdbool: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_bool_literal_stdbool: %s\n' "$1" >&2
    fail=1
}

# build_one <name> <source>: $TMP/<name>.sc -> $TMP/b.<name>/<name>.c, rc 0.
build_one() {
    bo=$1
    cat >"$TMP/$bo.craft"
    bo_rc=0
    sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/b.$bo" \
        "$TMP/$bo.craft" -o "$TMP/$bo" >"$TMP/$bo.build.out" \
        2>"$TMP/$bo.build.err" || bo_rc=$?
    if [ "$bo_rc" -eq 0 ]; then
        pass "$bo: craft build exits 0"
    else
        bad "$bo: craft build exited $bo_rc: $(tr '\n' ' ' <"$TMP/$bo.build.err")"
    fi
    return "$bo_rc"
}

# cc_check <name>: both C compilers accept $TMP/b.<name>/<name>.c under the
# pedantic -Werror set the translated-test runner (and this suite) uses.
cc_check() {
    cc_name=$1
    cc_src=$TMP/b.$cc_name/$cc_name.c
    if [ ! -f "$cc_src" ]; then
        bad "$cc_name: no generated C at $cc_src"
        return
    fi
    for cc in gcc clang; do
        command -v "$cc" >/dev/null 2>&1 || continue
        cc_rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            -c "$cc_src" -o "$TMP/$cc_name.$cc.o" >"$TMP/$cc_name.$cc.out" \
            2>"$TMP/$cc_name.$cc.err" || cc_rc=$?
        if [ "$cc_rc" -eq 0 ]; then
            pass "$cc_name: $cc accepts the emitted C under -Wpedantic -Werror"
        else
            bad "$cc_name: $cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/$cc_name.$cc.err")"
        fi
    done
}

# run_exit <name> <wanted>
run_exit() {
    re_name=$1
    re_want=$2
    re_rc=0
    sc_cmd 30 "$TMP/$re_name" >"$TMP/$re_name.run.out" \
        2>"$TMP/$re_name.run.err" || re_rc=$?
    if [ "$re_rc" -eq "$re_want" ]; then
        pass "$re_name: program exits $re_want"
    else
        bad "$re_name: program exit $re_rc, wanted $re_want (stderr: $(tr '\n' ' ' <"$TMP/$re_name.run.err"))"
    fi
}

# --- a literal in a condition, with no spelled `bool` anywhere ------------
build_one lit <<'SC'
fn main() -> i32 { if false { return 1; } return 0; }
SC
if [ -f "$TMP/b.lit/lit.c" ]; then
    if grep -qE '^#include <stdbool\.h>$' "$TMP/b.lit/lit.c"; then
        pass "lit: the emitted C includes <stdbool.h> for a bare false literal"
    else
        bad "lit: no '#include <stdbool.h>' in the emitted C"
    fi
    if grep -qF 'if (false)' "$TMP/b.lit/lit.c"; then
        pass "lit: the literal is still spelled false, not 0"
    else
        bad "lit: no 'if (false)' in the emitted C"
    fi
fi
cc_check lit
if [ "$fail" -eq 0 ]; then
    run_exit lit 0
fi

# --- the same literal through an operator, a match, a cast and for (;;) ---
build_one shapes <<'SC'
fn tally(p_on: bool) -> i32 {
    if !p_on { return 1; }
    return 0;
}

fn main() -> i32 {
    if false { return 1; }
    var t: bool = true;
    if !t { return 2; }
    var k: i32 = 0;
    match t {
        true => { k = 40; }
        false => { k = 0; }
    }
    while true {
        k = k + 1;
        if k >= 42 { break; }
    }
    return k - 1 + tally(false) + (false as i32) + (true as i32) - 1;
}
SC
if [ -f "$TMP/b.shapes/shapes.c" ]; then
    if grep -qE '^#include <stdbool\.h>$' "$TMP/b.shapes/shapes.c"; then
        pass "shapes: the emitted C includes <stdbool.h>"
    else
        bad "shapes: no '#include <stdbool.h>' in the emitted C"
    fi
    if grep -qE 'while \(1\)|for \(; ; \)|while \(true\)' "$TMP/b.shapes/shapes.c"; then
        pass "shapes: while true is spelled with a constant condition and still compiles"
    else
        bad "shapes: no constant-condition loop in the emitted C"
    fi
    if grep -qF '(true)' "$TMP/b.shapes/shapes.c" &&
        grep -qF '(false)' "$TMP/b.shapes/shapes.c"; then
        pass "shapes: the match arms and the cast keep the literal spelling"
    else
        bad "shapes: the emitted C does not spell both literals"
    fi
fi
cc_check shapes
if [ "$fail" -eq 0 ]; then
    run_exit shapes 42
fi

# --- no bool anywhere: the header must stay out of the C -------------------
build_one plain <<'SC'
fn main() -> i32 { var x: i32 = 3; return x; }
SC
if [ -f "$TMP/b.plain/plain.c" ]; then
    if grep -q 'stdbool' "$TMP/b.plain/plain.c"; then
        bad "plain: the emitted C includes <stdbool.h> without a bool in the program"
    else
        pass "plain: a program with no bool and no bool literal includes no <stdbool.h>"
    fi
fi
cc_check plain
if [ "$fail" -eq 0 ]; then
    run_exit plain 3
fi

exit "$fail"
