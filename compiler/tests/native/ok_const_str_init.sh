#!/bin/sh
# ISS-205(1): a `str` const lowers to a braced sc_str, not a helper call.
#
# `const S: str = "hi";` was accepted by the checker and lowered to
# `static const sc_str g_S = sc_str_from_c("hi");`.  sc_str_from_c is a call,
# and C99 6.6p7 rejects a call in the initialiser of an object with static
# storage duration, so gcc and clang answered "initializer element is not
# constant".  A non-printable literal took the sc_slit path and produced
# `sc_str_lit(sc_slit_..., n)`, also a call.
#
# sc_str is `{ const char *ptr; size_t len; }` in runtime/craft_str.h (its
# field names and layout are what layout_type emits for TY_STR), and the
# literal's bytes are a static array with a trailing NUL, so the constant is
# spelled `{ .ptr = "...", .len = n }` through emit_const_scalar, the same
# place integer/bool/char consts are rendered.  The length is explicit, so an
# embedded NUL and other non-printable bytes survive without strlen.
#
# The fixture covers a plain `str`, an explicit `str(static)`, a raw string,
# a byte string with an embedded NUL and a non-printable byte, and the empty
# string.  It checks the emitted declarations, pins the runtime's sc_str field
# names and layout, compiles the emitted C on gcc and clang with -Wpedantic
# -Werror, and runs the program: exit 31 = 1+2+4+8+16, one bit per constant
# whose bytes and length match the literal in a match pattern.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_const_str_init)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_const_str_init: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_const_str_init: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/sc.craft" <<'SC'
const S: str = "hi";
const T: str(static) = "tab\tx";
const B: str = "a\x00b\x01";
const R: str = r#"raw "x""#;
const E: str = "";

fn tag(s: str) -> i32 {
    match s {
        "hi" => { return 1; }
        "tab\tx" => { return 2; }
        "a\x00b\x01" => { return 4; }
        r#"raw "x""# => { return 8; }
        "" => { return 16; }
        _ => { return 0; }
    }
}

fn main() -> i32 {
    return tag(S) + tag(T) + tag(B) + tag(R) + tag(E);
}
SC

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/sc.craft" -o "$TMP/sc" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/sc.c
if [ -f "$C" ]; then
    if grep -qF 'g_S = { .ptr = "hi", .len = 2 };' "$C"; then
        pass "a plain str const is a braced sc_str constant"
    else
        bad "no 'g_S = { .ptr = \"hi\", .len = 2 };' in the emitted C"
        grep -n 'g_S' "$C" >&2 || true
    fi
    if grep -qF 'g_T = { .ptr = "tab\x09x", .len = 5 };' "$C"; then
        pass "a str(static) const is a braced sc_str constant"
    else
        bad "no braced str(static) constant for g_T"
        grep -n 'g_T' "$C" >&2 || true
    fi
    if grep -qF 'g_B = { .ptr = "a\x00" "b\x01", .len = 4 };' "$C"; then
        pass "a byte string with a NUL is a braced sc_str constant"
    else
        bad "no braced byte-string constant for g_B"
        grep -n 'g_B' "$C" >&2 || true
    fi
    if grep -qF 'g_R = { .ptr = "raw \"x\"", .len = 7 };' "$C"; then
        pass "a raw str const is a braced sc_str constant"
    else
        bad "no braced raw-string constant for g_R"
        grep -n 'g_R' "$C" >&2 || true
    fi
    if grep -qF 'g_E = { .ptr = "", .len = 0 };' "$C"; then
        pass "the empty str const is a braced sc_str constant"
    else
        bad "no braced empty-string constant for g_E"
        grep -n 'g_E' "$C" >&2 || true
    fi
    if grep -qE '^static const sc_str g_[A-Z] = sc_str_[a-z_]+\(' "$C"; then
        bad "a file-scope str const initialiser is still a helper call"
        grep -nE '^static const sc_str g_[A-Z] = sc_str_' "$C" >&2 || true
    else
        pass "no file-scope str const initialiser is a helper call"
    fi
else
    bad "no generated C at $C"
fi

# The braced spelling names the runtime's fields, so the fields must be the
# ones sc_str actually has: `ptr` first, `len` at the pointer's size (the
# layout layout_type emits for TY_STR, layout_pair(LP_PTR, LP_USIZE)).
cat >"$TMP/layout.c" <<'C'
#include "craft_str.h"
#include <stddef.h>
_Static_assert(offsetof(sc_str, ptr) == 0, "sc_str.ptr is the first field");
_Static_assert(offsetof(sc_str, len) == sizeof(const char *),
               "sc_str.len follows the pointer");
_Static_assert(sizeof(sc_str) == sizeof(const char *) + sizeof(size_t),
               "sc_str is { pointer, usize } with no padding");
C

cc_list=
for cc in gcc clang; do
    if command -v "$cc" >/dev/null 2>&1; then
        cc_list="$cc_list $cc"
    fi
done
if [ -z "$cc_list" ]; then
    printf 'SKIP ok_const_str_init: no C compiler on PATH\n'
else
    for cc in $cc_list; do
        rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            -c "$TMP/layout.c" -o "$TMP/layout.o" \
            >"$TMP/layout.out" 2>"$TMP/layout.err" || rc=$?
        if [ "$rc" -eq 0 ]; then
            pass "$cc sees sc_str as { ptr, len } with the TY_STR layout"
        else
            bad "$cc rejects the sc_str layout probe: $(tr '\n' ' ' <"$TMP/layout.err")"
        fi
        rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            -c "$C" -o "$TMP/sc.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
        if [ "$rc" -eq 0 ]; then
            pass "$cc accepts the emitted C under -Wpedantic -Werror"
        else
            bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc.err")"
        fi
    done
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/sc" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 31 ]; then
        pass "program exits 31 (reads the const strings by bytes and length)"
    else
        bad "program exit $rc, wanted 31 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

exit "$fail"
