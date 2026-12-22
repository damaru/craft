#!/bin/sh
# ISS-179: an array-typed function result or parameter.
#
# `fn f() -> [16]i32 { ... return a; }` checked clean and then failed in the C
# compiler with "expected identifier or '(' before '[' token": ctype_of() spells
# an array as a C array declarator, so the prototype came out as
# `int32_t [16] sc_F1f(void);`, and a C function cannot return an array.
# The parameter had the same representation defect in a quieter form: C
# accepted `int32_t p_a[4]`, but it decays to a pointer, losing by-value copy
# and sizeof.
#
# An array-typed function result or parameter now spells as a box struct
# `typedef struct { int32_t d[16]; } sc_arrw_arr16_i32;` whose only member is
# the array itself, so size, alignment and every offset are the array's and the
# layout model is unchanged.  C assigns, passes and returns the struct by
# value.  The box's `wrap`/`store` helpers copy the object representation
# through unsigned char, and each is emitted only where a use asks for it so a
# prototype that boxes a parameter triggers no -Wunused-function.  Raw C
# arrays stay the representation of every local, field, element and global;
# the lowerings at the boundary convert:
#   - prototype/definition: box result, box parameter (emit_item.c fn_sig)
#   - call: argument wrapped; result exposed as the temporary array `(f()).d`
#     (emit_expr.c ex_call)
#   - return and value tail: wrapped (emit_stmt.c)
#   - declaration/assignment from an array expression: byte copy, because C
#     cannot initialise or assign an array from an array expression
#   - a discarded array call: `(void)((f()).d);` so -Wunused-value stays quiet
#
# The fixture covers the exact report shape, a literal and a parameter result,
# nested arrays, an array of structs, a call result indexed directly, call
# chains, a discarded call, and gcc and clang under -Wpedantic -Werror.  The
# program exits 82 = 7 + 12 + 7 + 10 + 10 + 10 + 26.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_array_result_param)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_array_result_param: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_array_result_param: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/arr.craft" <<'SC'
struct P { x: i32, y: i32 }

fn mk() -> [16]i32 {
    var a: [16]i32 = [0, ..];
    a[3] = 7;
    return a;
}
fn lit() -> [4]i32 { [1, 2, 3, 4] }
fn ident(a: [4]i32) -> [4]i32 { return a; }
fn sum4(a: [4]i32) -> i32 { return a[0] + a[1] + a[2] + a[3]; }
fn mat() -> [2][2]i32 { var m: [2][2]i32 = [[1, 2], [3, 4]]; return m; }
fn msum(m: [2][2]i32) -> i32 { return m[0][1] + m[1][0]; }
fn pts() -> [2]P {
    var p: [2]P = [P { x: 5, y: 6 }, P { x: 7, y: 8 }];
    return p;
}
fn psum(p: [2]P) -> i32 { return p[0].x + p[1].y; }
fn chain(a: [4]i32) -> i32 { return sum4(ident(a)); }

fn main() -> i32 {
    var a: [16]i32 = mk();
    var b: [4]i32 = lit();
    var c: [4]i32 = ident(b);
    c = ident([9, 10, 11, 12]);
    var m: [2][2]i32 = mat();
    var p: [2]P = pts();
    var direct: i32 = mk()[3];
    var d: i32 = sum4(lit());
    var e: i32 = chain(b);
    var f: i32 = msum(mat()) + msum(m);
    var g: i32 = psum(p) + psum(pts());
    mk();
    return a[3] + c[3] + direct + d + e + f + g;
}
SC

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/arr.craft" -o "$TMP/arr" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/arr.c
if [ -f "$C" ]; then
    if grep -qF 'typedef struct { int32_t d[16]; } sc_arrw_arr16_i32;' "$C"; then
        pass "an array type gets a box struct whose member is the array"
    else
        bad "the [16]i32 box typedef is missing"
        grep -n 'sc_arrw_arr16' "$C" >&2 || true
    fi
    if grep -qF 'sc_arrw_arr16_i32 sc_F2mk(void);' "$C"; then
        pass "an array result is spelled as the box struct, not an array"
    else
        bad "the array result prototype is not boxed"
        grep -n 'sc_F2mk' "$C" >&2 || true
    fi
    if grep -qF 'sc_arrw_arr4_i32 sc_F5ident(sc_arrw_arr4_i32 p_a);' "$C"; then
        pass "an array parameter is passed by value as the box struct"
    else
        bad "the array parameter is not boxed"
        grep -n 'sc_F5ident' "$C" >&2 || true
    fi
    if grep -qE 'int32_t \[[0-9]+\] sc_F' "$C"; then
        bad "a function still has a C array return spelling"
        grep -nE 'int32_t \[[0-9]+\] sc_F' "$C" >&2 || true
    else
        pass "no function result or parameter spells a C array type"
    fi
    if grep -qF 'return sc_arrw_arr16_i32_wrap(l_a);' "$C"; then
        pass "return wraps the local array into the box"
    else
        bad "the return does not wrap the array"
        grep -n 'sc_F2mk' "$C" >&2 || true
    fi
    if grep -qF 'return sc_arrw_arr4_i32_wrap(p_a.d);' "$C"; then
        pass "an array parameter names its box member and returns it wrapped"
    else
        bad "the parameter return is wrong"
        grep -n 'sc_F5ident' "$C" >&2 || true
    fi
    if grep -qF 'sc_arrw_arr2_arr2_i32_store(l_m, (sc_F3mat()).d);' "$C"; then
        pass "a nested array result is copied out of the box member"
    else
        bad "the nested array copy is missing"
        grep -n 'l_m' "$C" >&2 || true
    fi
    if grep -qF 'sc_arrw_arr2_sc_T1P_wrap((sc_F3pts()).d)' "$C"; then
        pass "an array-of-structs result passes on wrapped"
    else
        bad "the array-of-structs wrap is missing"
        grep -n 'sc_F3pts' "$C" >&2 || true
    fi
    if grep -qF 'int32_t l_direct = ((sc_F2mk()).d)[sc_H5indexGP3i32E' "$C"; then
        pass "a call result is indexed through its temporary array member"
    else
        bad "the direct index of a call result is missing"
        grep -n 'l_direct' "$C" >&2 || true
    fi
    if grep -qF 'sc_arrw_arr4_i32_store(l_c, (sc_F5ident(sc_arrw_arr4_i32_wrap(((int32_t [4]){ ((int32_t)9)' "$C"; then
        pass "a whole-array assignment copies, and a literal argument is wrapped"
    else
        bad "the array assignment shape is wrong"
        grep -n 'l_c' "$C" >&2 || true
    fi
    if grep -qF '(void)((sc_F2mk()).d);' "$C"; then
        pass "a discarded array call casts the result to void"
    else
        bad "the discarded array call is not silenced"
        grep -n 'sc_F2mk()).d' "$C" >&2 || true
    fi
    if grep -qF 'E600-slice' "$C"; then
        bad "the emitted C still carries an E600-slice marker"
    else
        pass "the emitted C carries no E600-slice marker"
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
    printf 'SKIP ok_array_result_param: no C compiler on PATH\n'
else
    for cc in $cc_list; do
        rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            -c "$C" -o "$TMP/arr.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
        if [ "$rc" -eq 0 ]; then
            pass "$cc accepts the emitted C under -Wpedantic -Werror"
        else
            bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc.err")"
        fi
    done
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/arr" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 82 ]; then
        pass "program exits 82 (every array result and parameter round-trips)"
    else
        bad "program exit $rc, wanted 82 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

exit "$fail"
