#!/bin/sh
# ISS-180: an `unsafe { … }`-wrapped file-scope initialiser.
#
#     var g: i32 = 0;
#     var p: ptr i32 = unsafe { (&g) as ptr i32 };
#
# checked clean and then failed to lower: "global initialiser of 'p' is not
# lowerable".  Without the `unsafe` wrapper the same line is E401 (access to a
# `var` global outside `unsafe`, 7fa4408), so there was no way at all to take
# the address of a mutable global at file scope: the safe spelling was
# rejected by the checker and the unsafe one by the emitter.
#
# For lowering, `unsafe { e }` is `e`: the checker has already decided the
# block's own tokens are trusted (§12.1) and the emitter enforces no safety
# rule of its own.  The typer builds the block as an HX_BLOCK whose body is
# one tail expression, so emit_expr.c's dispatcher now has a block arm that
# unwraps exactly that value shape (no statements, one tail) and leaves a
# block with statements unlowerable rather than dropping it.
#
# The fixture keeps a scalar pointer, a pointer inside a struct literal and a
# pointer to a `const` global all at file scope, checks the emitted
# initialisers are address constants, compiles the C under -Wpedantic -Werror
# with gcc and clang, and runs it: exit 32 = 5 + 5 + 4 + 9 + 9.  The global is
# deliberately a `var`: making it `const` would test a different defect (and
# an earlier batch did exactly that inside two native fixtures).
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_unsafe_global)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_global_unsafe_init: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_global_unsafe_init: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/u.craft" <<'EOF'
struct S { p: ptr i32, n: i32 }

var g: i32 = 5;

// A `var` global may be borrowed only inside `unsafe` (§6.4, E401), so the
// file-scope initialiser of a pointer to it has to be an unsafe block.
var p: ptr i32 = unsafe { (&g) as ptr i32 };
var s: S = S { p: unsafe { (&g) as ptr i32 }, n: 4 };

// The same path for a `const` global, which needs no `unsafe`, and through
// the unsafe wrapper as well: the wrapper is a shape, not a special case.
const k: i32 = 9;
var q: ptr i32 = (&k) as ptr i32;
var r: ptr i32 = unsafe { (&k) as ptr i32 };

fn main() -> i32 {
    var sum: i32 = 0;
    unsafe {
        sum = *p + *s.p + s.n + *q + *r;
    }
    return sum;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/u.craft" -o "$TMP/u" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/u.c
if [ -f "$C" ]; then
    if grep -qF 'g_p = ((int32_t *)((&(g_g))));' "$C"; then
        pass "an unsafe-block initialiser lowers to the address constant"
    else
        bad "no address constant for the unsafe-block pointer global"
        grep -n 'g_p' "$C" >&2 || true
    fi
    if grep -qF 'g_s = { .p = ((int32_t *)((&(g_g)))), .n = 4 };' "$C"; then
        pass "a struct field holding an unsafe-block pointer is a brace initialiser"
    else
        bad "the struct global with an unsafe-block pointer field is not emitted as expected"
        grep -n 'g_s' "$C" >&2 || true
    fi
    if grep -qF 'g_q = ((int32_t *)((&(g_k))));' "$C"; then
        pass "the const global pointer still lowers"
    else
        bad "the const global pointer regressed"
        grep -n 'g_q' "$C" >&2 || true
    fi
    if grep -qF 'g_r = ((int32_t *)((&(g_k))));' "$C"; then
        pass "the unsafe wrapper around a const borrow lowers identically"
    else
        bad "the unsafe-wrapped const borrow did not lower"
        grep -n 'g_r' "$C" >&2 || true
    fi
    cc_list=
    for cc in gcc clang; do
        if command -v "$cc" >/dev/null 2>&1; then
            cc_list="$cc_list $cc"
        fi
    done
    if [ -z "$cc_list" ]; then
        printf 'SKIP ok_global_unsafe_init: no C compiler on PATH\n'
    else
        for cc in $cc_list; do
            rc=0
            sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
                -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
                -c "$C" -o "$TMP/u.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
            if [ "$rc" -eq 0 ]; then
                pass "$cc accepts the emitted C under -Wpedantic -Werror"
            else
                bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc.err")"
            fi
        done
    fi
else
    bad "no generated C at $C"
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/u" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 32 ]; then
        pass "program exits 32 (reads 5 through each pointer)"
    else
        bad "program exit $rc, wanted 32 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

exit "$fail"
