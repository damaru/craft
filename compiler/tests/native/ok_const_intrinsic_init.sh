#!/bin/sh
# ISS-211(2): a folded intrinsic called as a plain function is a constant.
#
# `const L: u32 = line();` and `const F: str = file();` were refused with
#
#   E600-slice: the call to 'line' in a file-scope initialiser is not a
#   constant expression (C99 6.6p7)
#
# even though the CT interpreter folds them.  ISS-205(2)'s
# call_is_folded_intrinsic recognised only the member-call shape
# (min_value/max_value) of the folded table.  The interpreter's registry
# (ct/intrinsic.c) is the builtin table:
#
#   prelude    eval, error, file, line
#   std/target ARCH, OS, ENDIAN, PTR_BITS, USIZE_BITS, HOSTED, DEBUG, HAS_*
#   std/meta   the `comptime fn` queries (static_assert, try_eval, kind_of,
#              type_name, fields_of, variants_of, underlying_of, params_of,
#              uses_param, embed, embed_str, category, fits, cat_name, type_of,
#              token_kind, children, ident_text, literal_text, column, text_of,
#              concat, to_text, to_hex, bytes, from_bytes, ident)
#
# Of these, file() (CV_STR = the source path as the source map recorded the
# call) and line() (CV_INT = the 1-based source line of the call) and the five
# std/target queries fold to a value with a C constant spelling and are
# accepted; error() traps (does not fold) and eval() returns a token, so
# neither yields a C constant, and the std/meta `comptime fn` queries are expanded to
# a literal before lowering, never reaching the emitter as a call.  The
# recogniser requires a bodiless DK_FN in a compiler-provided unit looked up by
# unit and name via ct_intrinsic_for, so an ordinary user call stays refused by
# name with the same C99 6.6p7 message (checked below).
#
# The fixture checks the folded values in the emitted C, compiles it on gcc
# and clang under -Wpedantic -Werror, and runs it: exit 15 = 1+2+4+8 for line
# arithmetic, file()'s bytes, PTR_BITS and OS.  line()'s value is the
# line the call was written on, computed from the generated source.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_const_intrinsic)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_const_intrinsic_init: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_const_intrinsic_init: %s\n' "$1" >&2
    fail=1
}

SRC=$TMP/intr.craft
cat >"$SRC" <<SC
use t = include("target.craft");
const L: u32 = line();
const L2: u32 = line() + 1;
const F: str = file();
const BITS: u32 = t.PTR_BITS;
const LINUX: bool = t.OS == t.Os.Linux;

fn tagfile(s: str) -> i32 {
    match s {
        "$SRC" => { return 2; }
        _ => { return 0; }
    }
}

fn main() -> i32 {
    var r: i32 = 0;
    if L2 == L + 2 { r = r + 1; }
    r = r + tagfile(F);
    if BITS == 64 { r = r + 4; }
    if LINUX { r = r + 8; }
    return r;
}
SC

wantL=$(grep -n '^const L: u32 = line();' "$SRC" | cut -d: -f1)
wantL2=$(grep -n '^const L2: u32 = line() + 1;' "$SRC" | cut -d: -f1)
wantL2=$((wantL2 + 1))

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" --std-dir "$SC_ROOT/std" build --emit=legacy --keep-c \
    --build-dir "$TMP/build" "$SRC" -o "$TMP/intr" \
    >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/intr.c
if [ -f "$C" ]; then
    if grep -qF "g_L = ((uint32_t)${wantL}u);" "$C"; then
        pass "line() folds to the source line of the call"
    else
        bad "g_L is not the folded line $wantL"
        grep -n 'g_L' "$C" >&2 || true
    fi
    if grep -qF "g_L2 = ((uint32_t)${wantL2}u);" "$C"; then
        pass "line() inside a larger constant expression folds too"
    else
        bad "g_L2 is not the folded line $wantL2"
        grep -n 'g_L2' "$C" >&2 || true
    fi
    if grep -qF "g_F = { .ptr = \"$SRC\", .len = ${#SRC} };" "$C"; then
        pass "file() folds to the braced path constant"
    else
        bad "g_F is not the folded braced sc_str for '$SRC'"
        grep -n 'g_F' "$C" >&2 || true
    fi
    if grep -qF 'g_BITS = ((uint32_t)64u);' "$C"; then
        pass "a std/target intrinsic folds to its value"
    else
        bad "g_BITS is not the folded target pointer width"
        grep -n 'g_BITS' "$C" >&2 || true
    fi
    if grep -qF 'g_LINUX = true;' "$C"; then
        pass "a boolean std/target intrinsic folds to its value"
    else
        bad "g_LINUX is not the folded target flag"
        grep -n 'g_LINUX' "$C" >&2 || true
    fi
    if grep -qE '^static const [^=]*g_(L|L2|F|BITS|LINUX)\b.*\b(line|file|PTR_BITS|OS)\(' "$C"; then
        bad "the emitted C still names an intrinsic call"
        grep -nE 'g_(L|L2|F|BITS|LINUX)\b.*\b(line|file|PTR_BITS|OS)\(' "$C" >&2 || true
    else
        pass "the emitted C has no folded intrinsic call left"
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
    printf 'SKIP ok_const_intrinsic_init: no C compiler on PATH\n'
else
    for cc in $cc_list; do
        rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            -c "$C" -o "$TMP/intr.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
        if [ "$rc" -eq 0 ]; then
            pass "$cc accepts the emitted C under -Wpedantic -Werror"
        else
            bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc.err")"
        fi
    done
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/intr" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 15 ]; then
        pass "program exits 15 (reads the folded constants)"
    else
        bad "program exit $rc, wanted 15 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

# An ordinary user call in a const initialiser is still refused, by name.
cat >"$TMP/call.craft" <<'SC'
fn helper() -> i32 { return 3; }
const X: i32 = helper();
fn main() -> i32 { return X; }
SC
rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/b_call" \
    "$TMP/call.craft" -o "$TMP/call" >"$TMP/call.out" 2>"$TMP/call.err" || rc=$?
if [ "$rc" -ne 0 ] &&
    grep -qF "the call to 'helper' in a file-scope initialiser is not a constant expression (C99 6.6p7)" "$TMP/call.err"; then
    pass "an ordinary user call in a const initialiser is still refused by name"
else
    bad "user call refusal: rc=$rc, said $(tr '\n' ' ' <"$TMP/call.err")"
fi

exit "$fail"
