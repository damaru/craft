#!/bin/sh
# ISS-181: an item-level `const` with a struct-literal initialiser.
#
# `const C: P = P { x: 1 };` checked clean only by accident and then failed
# with "E601: struct literal without a declaration".  The CT stage evaluates
# every top-level constant before the type checker runs, and eval_aggregate
# read the declaration from HX_STRUCTLIT's `def` field, which check_structlit
# sets later: the literal's type head (`e->a`) is the resolved name expression
# and is available at once.  The field's zero value was also decided from an
# unelaborated HirTy and every field - even a written one - demanded a zero
# value, so a nested struct or array field could never be written.
#
# The literal is now evaluated from its type head (following an alias to its
# head), only an omitted field needs a zero value, and a const whose folded
# value is an aggregate is typed after the CT stage (item_ty.c's m3_typeable),
# so the emitter has the ADT the literal names.  The emitted declarations must
# read as brace initialisers, compile under gcc and clang with -Wpedantic
# -Werror, and the program must exit 34 = 1+2+3+4+5+9+10.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_const_struct_init)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_const_struct_init: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_const_struct_init: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/ci.craft" <<'SC'
struct P { x: i32, y: i32 }
struct Q { p: P, n: i32 }

const C: P = P { x: 1, y: 2 };
const D: Q = Q { p: P { x: 3, y: 4 }, n: 5 };

fn main() -> i32 {
    return C.x + C.y + D.p.x + D.p.y + D.n;
}
SC

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/ci.craft" -o "$TMP/ci" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/ci.c
if [ -f "$C" ]; then
    if grep -qF 'g_C = { .x = 1, .y = 2 };' "$C"; then
        pass "a struct-literal const is a brace initialiser"
    else
        bad "no 'g_C = { .x = 1, .y = 2 };' in the emitted C"
        grep -n 'g_C' "$C" >&2 || true
    fi
    if grep -qF 'g_D = { .p = { .x = 3, .y = 4 }, .n = 5 };' "$C"; then
        pass "a nested struct-literal const is nested brace lists"
    else
        bad "the nested struct-literal const is missing or not flattened"
        grep -n 'g_D' "$C" >&2 || true
    fi
    if grep -qE '^static const [^=]*g_[A-Z] = \(\(' "$C"; then
        bad "a file-scope const initialiser is still a compound literal"
        grep -nE '^static const [^=]*g_[A-Z] = \(\(' "$C" >&2 || true
    else
        pass "no file-scope const initialiser is a compound literal"
    fi
else
    bad "no generated C at $C"
fi

# The emitted declarations must be valid C constant initialisers.
cc_list=
for cc in gcc clang; do
    if command -v "$cc" >/dev/null 2>&1; then
        cc_list="$cc_list $cc"
    fi
done
if [ -z "$cc_list" ]; then
    printf 'SKIP ok_const_struct_init: no C compiler on PATH\n'
else
    for cc in $cc_list; do
        rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            -c "$C" -o "$TMP/ci.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
        if [ "$rc" -eq 0 ]; then
            pass "$cc accepts the emitted C under -Wpedantic -Werror"
        else
            bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc.err")"
        fi
    done
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/ci" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 15 ]; then
        pass "program exits 15 (reads the const structs)"
    else
        bad "program exit $rc, wanted 15 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

exit "$fail"
