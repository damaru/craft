#!/bin/sh
# ISS-211(1): a `str` inside a const aggregate is a braced sc_str constant.
#
# ISS-205(1) gave a top-level `str` const the braced `{ .ptr, .len }` form,
# but the aggregate path still rendered each field through the ordinary
# expression renderer:
#
#   struct S { s: str }
#   const C: S = S { s: "hi" };
#   -> static const sc_T1S g_C = { .s = sc_str_from_c("hi") };
#   gcc: error: initializer element is not constant
#
# C99 6.6p7 rejects the helper call in the initialiser of an object with
# static storage duration.  The same braced form belongs at the field/element
# emission site (emit_struct_expr.c's render_init and emit_index_expr.c's
# sub_init, both asking emit_expr.c's emit_str_const_init).  A file-scope `var`
# initialised with such a struct takes the same path.
#
# The fixture covers a const struct with a `str`, a `var` struct (with an
# embedded NUL so the length form matters), a const array of `str`, and a
# nested aggregate (struct in struct, array of str in struct).  It checks the
# emitted declarations, compiles the C on gcc and clang with -Wpedantic
# -Werror, and runs it: exit 127 = 1+2+4+8+16+32+64, one bit per string read
# through a match on its bytes and length.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_const_agg_str)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_const_agg_str_init: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_const_agg_str_init: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/agg.craft" <<'SC'
struct S { s: str }
struct Wrap { inner: S, t: [2]str, n: i32 }
const C: S = S { s: "hi" };
var V: S = S { s: "v\x00a" };
const A: [2]str = ["a", "b"];
const W: Wrap = Wrap { inner: S { s: "in" }, t: ["x", "y"], n: 5 };

fn tag(s: str) -> i32 {
    match s {
        "hi" => { return 1; }
        "v\x00a" => { return 2; }
        "a" => { return 4; }
        "b" => { return 8; }
        "in" => { return 16; }
        "x" => { return 32; }
        "y" => { return 64; }
        _ => { return 0; }
    }
}

fn main() -> i32 {
    var r: i32 = tag(C.s) + unsafe { tag(V.s) } + tag(A[0]) + tag(A[1]);
    r = r + tag(W.inner.s) + tag(W.t[0]) + tag(W.t[1]);
    return r;
}
SC

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/agg.craft" -o "$TMP/agg" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/agg.c
if [ -f "$C" ]; then
    if grep -qF 'g_C = { .s = { .ptr = "hi", .len = 2 } };' "$C"; then
        pass "a const struct's str field is a braced sc_str constant"
    else
        bad "no braced str field for g_C"
        grep -n 'g_C' "$C" >&2 || true
    fi
    if grep -qF 'g_V = { .s = { .ptr = "v\x00" "a", .len = 3 } };' "$C"; then
        pass "a file-scope var struct's str field is a braced sc_str constant"
    else
        bad "no braced str field (with embedded NUL) for g_V"
        grep -n 'g_V' "$C" >&2 || true
    fi
    if grep -qF 'g_A[2] = { { .ptr = "a", .len = 1 }, { .ptr = "b", .len = 1 } };' "$C"; then
        pass "a const array of str is a list of braced sc_str constants"
    else
        bad "no braced sc_str elements for g_A"
        grep -n 'g_A' "$C" >&2 || true
    fi
    if grep -qF '.inner = { .s = { .ptr = "in", .len = 2 } }' "$C" &&
        grep -qF '.t = { { .ptr = "x", .len = 1 }, { .ptr = "y", .len = 1 } }' "$C"; then
        pass "a nested aggregate's str fields and elements are braced constants"
    else
        bad "nested aggregate str fields are not braced sc_str constants"
        grep -n 'g_W' "$C" >&2 || true
    fi
    if grep -qE '^static (const )?sc_[A-Za-z0-9_]+ g_(C|V|A|W)\b.*sc_str_from_c' "$C"; then
        bad "a global aggregate initialiser still calls sc_str_from_c"
        grep -nE 'g_(C|V|A|W)\b.*sc_str_from_c' "$C" >&2 || true
    else
        pass "no global aggregate initialiser calls sc_str_from_c"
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
    printf 'SKIP ok_const_agg_str_init: no C compiler on PATH\n'
else
    for cc in $cc_list; do
        rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            -c "$C" -o "$TMP/agg.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
        if [ "$rc" -eq 0 ]; then
            pass "$cc accepts the emitted C under -Wpedantic -Werror"
        else
            bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc.err")"
        fi
    done
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/agg" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 127 ]; then
        pass "program exits 127 (reads every aggregate string by bytes and length)"
    else
        bad "program exit $rc, wanted 127 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

exit "$fail"
