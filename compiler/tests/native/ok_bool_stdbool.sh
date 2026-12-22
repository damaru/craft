#!/bin/sh
# ISS-157: a `bool` in the generated C needs <stdbool.h>.
#
# The emitter spells the primitive as C's `bool` and its literals as `true` and
# `false` (spec/language.md §4.1, §6.4: `bool` is `bool` from `<stdbool.h>`,
# and the header is in the freestanding C99 set of Q172).  It never emitted the
# include, so `craft check` passed and `craft build` failed in the C compiler
# with "unknown type name 'bool'" -- for a local and, through the prototype,
# for a parameter too.  The emitted C is checked to be C99-pedantic clean on
# every available C compiler, which is the promise the choice of header rests
# on: `_Bool` with 0/1 literals would have been the other way to keep it, and
# it would have spelled the type differently from the binding the spec
# documents.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_bool_stdbool)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_bool_stdbool: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_bool_stdbool: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/b.craft" <<'EOF'
fn tally(p_on: bool, q_on: bool) -> i32 {
    if p_on { return 1; }
    if q_on { return 2; }
    return 3;
}

fn main() -> i32 {
    var b: bool = true;
    var c: bool = false;
    if b {
        if c { return 1; }
        return tally(false, true) + 40;
    }
    return 2;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/b.craft" -o "$TMP/b" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0 (the C compiler accepts the emitted C)"

if [ -f "$TMP/build/b.c" ]; then
    if grep -qE '^#include <stdbool\.h>$' "$TMP/build/b.c"; then
        pass "the emitted C includes <stdbool.h>"
    else
        bad "no '#include <stdbool.h>' in the emitted C"
    fi
    if grep -q 'bool p_p_on' "$TMP/build/b.c"; then
        pass "a bool parameter keeps the spec's 'bool' spelling"
    else
        bad "no 'bool' parameter in the emitted C"
    fi
else
    bad "no generated C at $TMP/build/b.c"
fi

# The C99 promise: -std=c99 -pedantic must accept the emitted C.  gcc and
# clang both, when both exist; #pragma STDC FP_CONTRACT is C99 but gcc only
# warns that it ignores it, so that one pragma warning is masked the same way
# `craft build` masks it.
cc_list=
for cc in gcc clang; do
    if command -v "$cc" >/dev/null 2>&1; then
        cc_list="$cc_list $cc"
    fi
done
if [ -z "$cc_list" ]; then
    printf 'SKIP ok_bool_stdbool: no C compiler on PATH\n'
else
    # The runtime headers the generated C includes are the ones `craft build`
    # passes as -I; SC_ROOT is the compiler directory, whatever build
    # directory the configuration under test uses.
    rtdir=$SC_ROOT/runtime
    for cc in $cc_list; do
        rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c99 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$rtdir" \
            -c "$TMP/build/b.c" -o "$TMP/b.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
        if [ "$rc" -eq 0 ]; then
            pass "$cc accepts the emitted C with -std=c99 -pedantic"
        else
            bad "$cc rejected the emitted C with -std=c99 -pedantic: $(tr '\n' ' ' <"$TMP/cc.err")"
        fi
    done
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/b" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 42 ]; then
        pass "program exits 42 (a bool local, a bool parameter, true and false)"
    else
        bad "program exit $rc, wanted 42 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

exit "$fail"
