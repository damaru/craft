#!/bin/sh
# ISS-190(a): a struct literal whose field has array type.
#
# `var s: S = S { a: [1, 2], n: 3 };` checked clean and then failed in the C
# compiler with "array initialized from non-constant array expression (near
# initialization for '(anonymous).a')".  This is ISS-168's defect (28dcd36)
# reached through the struct-literal field renderer: the field was rendered in
# expression position, so `[1, 2]` came out as the compound literal
# `((int32_t [2]){ 1, 2 })`, and C99 6.7.9p2 initialises a member of array type
# only from a brace-enclosed list.
#
# emit_struct_expr.c's render_init now decides the flag from the field value's
# own kind instead of inheriting the enclosing one: a member designator is an
# initialiser element whether the literal around it is a file-scope brace
# initialiser or a compound literal, so an aggregate literal field is always
# written as a brace list and any other field value clears the flag (a call
# argument or a cast operand keeps its compound-literal spelling).
#
# The fixture covers a plain struct, a struct nested in a struct, an array
# field inside a tuple field, an array of such structs, an assignment and a
# rebinding.  Each declaration must read as a brace list with no array-typed
# compound literal; the emitted C is compiled with gcc and clang under
# -Wpedantic -Werror (the failure is a C constraint, so only the C compiler
# sees it) and the program must exit 64 = 3 + 6 + 7 + 17 + 20 + 11.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_struct_array_field)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_struct_array_field: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_struct_array_field: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/field.craft" <<'SC'
struct In { a: [2]i32, k: i32 }
struct Out { inner: In, n: i32 }
struct Pair { t: ([2]i32, i32), m: i32 }

fn main() -> i32 {
    var s: In = In { a: [1, 2], k: 3 };
    var o: Out = Out { inner: In { a: [4, 5], k: 6 }, n: 7 };
    var p: Pair = Pair { t: ([8, 9], 10), m: 11 };
    var arr: [2]In = [In { a: [12, 13], k: 14 }, In { a: [15, 16], k: 17 }];
    var e: In = In { a: [0, 0], k: 0 };
    e = In { a: [18, 19], k: 20 };
    return s.k + o.inner.k + o.n + arr[1].k + e.k + p.m;
}
SC

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/field.craft" -o "$TMP/field" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/field.c
if [ -f "$C" ]; then
    if grep -qF '.a = { ((int32_t)1), ((int32_t)2) }, .k = 3 }' "$C"; then
        pass "an array-typed field is a brace list"
    else
        bad "the array-typed field is not a brace list"
        grep -n 'l_s' "$C" >&2 || true
    fi
    if grep -qF '.inner = { .a = { ((int32_t)4), ((int32_t)5) }, .k = 6 }, .n = 7 }' "$C"; then
        pass "a struct field is a brace list and its array field is too"
    else
        bad "the nested struct field is not a brace list"
        grep -n 'l_o' "$C" >&2 || true
    fi
    if grep -qF '.t = { .f0 = { ((int32_t)8), ((int32_t)9) }, .f1 = ((int32_t)10) }, .m = 11 }' "$C"; then
        pass "the array element of a tuple field is a brace list"
    else
        bad "the tuple field's array element is not a brace list"
        grep -n 'l_p' "$C" >&2 || true
    fi
    if grep -qF 'l_arr[2] = { { .a = { ((int32_t)12), ((int32_t)13) }, .k = 14 }' "$C"; then
        pass "an array of structs with array fields is a brace list"
    else
        bad "the array of structs is not a brace list"
        grep -n 'l_arr' "$C" >&2 || true
    fi
    if grep -qF 'l_e = ((sc_T' "$C"; then
        pass "an assignment from a struct literal still lowers"
    else
        bad "the assignment from a struct literal is missing"
        grep -n 'l_e' "$C" >&2 || true
    fi
    if grep -qE '\.a = \(\(int32_t \[[0-9]+\]\)\{' "$C"; then
        bad "an array-typed field is still a compound literal"
        grep -nE '\.a = \(\(int32_t \[' "$C" >&2 || true
    else
        pass "no array-typed field is spelled as a compound literal"
    fi
else
    bad "no generated C at $C"
fi

# The emitted C must implement the constraint that caught this, so compile it
# with both C compilers under -Wpedantic -Werror rather than trusting the
# build.  #pragma STDC FP_CONTRACT is accepted by gcc with a warning, so that
# one pragma warning is masked exactly as `craft build` masks it.
cc_list=
for cc in gcc clang; do
    if command -v "$cc" >/dev/null 2>&1; then
        cc_list="$cc_list $cc"
    fi
done
if [ -z "$cc_list" ]; then
    printf 'SKIP ok_struct_array_field: no C compiler on PATH\n'
else
    for cc in $cc_list; do
        rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            -c "$C" -o "$TMP/field.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
        if [ "$rc" -eq 0 ]; then
            pass "$cc accepts the emitted C under -Wpedantic -Werror"
        else
            bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc.err")"
        fi
    done
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/field" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 64 ]; then
        pass "program exits 64 (reads every field)"
    else
        bad "program exit $rc, wanted 64 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

exit "$fail"
