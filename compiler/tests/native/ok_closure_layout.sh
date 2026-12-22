#!/bin/sh
# A non-escaping closure borrow is two words, at compile time and at run time.
#
# language.md §7.6 Q123 and §9.5: a constructor applied to a function type is a
# closure type, and `ref((A) -> R)` / `mut((A) -> R)` -- the non-escaping stack
# closure -- lowers to the two-pointer C struct `{ fn_ptr, env_ptr }`.  Three
# models have to agree on that:
#
#   * the compile-time evaluator (`sizeof` in a `when`, src/ct/hir_layout.c);
#   * the layout the emitter asserts in the generated C (`sc_layout_chk_N`,
#     src/lower/ctype.c over the typer's layout ops);
#   * the C the emitter actually writes for the field.
#
# They did not.  hir_layout answered LK_PTR for `ref((A) -> R)` and folded
# `sizeof(S)` to 16, while the typer's ops said 24 -- and the emitter spelled
# the field `int32_t (**g)(int32_t)`, one word, so its own sc_layout_chk
# assertion failed to compile.  This fixture pins all three: `sizeof` through
# the compile-time path picks the exit code, and the same program only builds
# if the C-side layout assertion holds, i.e. if the emitted C really is 24
# bytes with `a` at offset 16.
#
#   struct S { g: ref((i32) -> i32), a: i32 }        size 24, a at 16
#   struct M { a: i32, h: mut((i32,i32) -> i32), b: u8 }   size 32, b at 24
#
# The `when` conditions are the comparison: a compile-time value other than
# the one the C compiler measures makes the program exit non-zero.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_closure_layout)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_closure_layout: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_closure_layout: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/closure.craft" <<'EOF'
struct S { g: ref((i32) -> i32), a: i32 }
struct M { a: i32, h: mut((i32, i32) -> i32), b: u8 }

fn sz_s() -> i32 {
    /* The compile-time `sizeof`, folded by src/ct/hir_layout.c. */
    when (sizeof(S) == 24) { return 24; }
    return 16;
}

fn sz_m() -> i32 {
    when (sizeof(M) == 32) { return 32; }
    return 20;
}

fn main() -> i32 {
    if sz_s() == 24 && sz_m() == 32 { return 24; }
    return 1;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/closure.craft" -o "$TMP/closure" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "craft build exits 0; every sc_layout_chk assertion holds in C"
else
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
fi

if [ -f "$TMP/build/closure.c" ]; then
    if grep -q 'typedef struct { int32_t (\*fn)(void \*, int32_t); void \*env; }' \
        "$TMP/build/closure.c"; then
        pass "ref closure is emitted as the two-pointer { fn_ptr, env_ptr } struct"
    else
        bad "no two-pointer closure struct for ref((i32) -> i32)"
    fi
    if grep -q '(\*\*' "$TMP/build/closure.c"; then
        bad "emitted C still spells a closure as a pointer to a function pointer"
    else
        pass "no pointer-to-function-pointer spelling"
    fi
    if grep -q 'sc_layout_chk_[0-9]*\[(sizeof(sc_T1S) == 24)' \
        "$TMP/build/closure.c"; then
        pass "the C-side layout check pins S at 24 bytes"
    else
        bad "no 24-byte layout assertion for S"
    fi
    if grep -q 'offsetof(sc_T1S, a) == 16' "$TMP/build/closure.c"; then
        pass "the C-side layout check puts S.a at offset 16"
    else
        bad "no offset-16 assertion for S.a"
    fi
else
    bad "no generated C at $TMP/build/closure.c"
fi

if [ -x "$TMP/closure" ]; then
    rc=0
    sc_cmd 30 "$TMP/closure" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 24 ]; then
        pass "compile-time sizeof(S) = 24 and sizeof(M) = 32, as the emitted C lays out"
    else
        bad "program exit $rc, wanted 24: the compile-time layout disagrees with the emitted C (stdout: $(tr '\n' ' ' <"$TMP/run.out"))"
    fi
else
    bad "no executable at $TMP/closure"
fi

exit "$fail"
