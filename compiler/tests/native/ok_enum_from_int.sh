#!/bin/sh
# ISS-207(4): the plain-enum associated function E.from_int(n) lowers to a
# checked switch returning Option(E), and None for a value outside the
# declared discriminant set.
#
# The call type-checked (E. from_int has type Option(E)) and then failed at
# lowering with "E600-slice: unsupported construct HX_CALL" because the
# HX_CALL/HX_MEMBER shape had no emitter arm: hir_core.c deliberately keeps
# the call, and nothing in src/lower claimed it.  It now lowers to a static
# inline helper per (enum, argument type) whose switch compares mathematical
# values: a signed argument is widened to int64_t, an unsigned one to
# uint64_t, so a narrow `: i8` enum does not match 253 after a truncating
# cast, and a discriminant that cannot equal the argument is dropped.  Each
# arm returns the same Option compound literal ex_variant writes (Option is
# the prelude payload enum None = 0, Some = 1), and the default is None.
#
# The fixture covers a valid index for a `: i32` enum, an out-of-range value
# returning None, a sparse enum, a `: i8` enum with a negative discriminant
# whose check must respect the narrow underlying type, an i8 and a u32
# argument, and a statement-position match destructuring both variants.  The
# emitted C must compile with gcc and clang under -Wpedantic -Werror and run
# to exit 0.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_enum_from_int)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_enum_from_int: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_enum_from_int: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/from_int.craft" <<'SC'
enum E: i32 { A = 1, B = 2 }
enum N: i8 { Lo = -3, Hi = 5 }
enum S: i32 { P = 1, Q = 9 }

fn e_some(n: i32) -> i32 {
    match E.from_int(n) {
        Option.Some(e) => { return e as i32; }
        Option.None => { return -1; }
    }
}
fn e_some_i64(n: i64) -> i32 {
    match E.from_int(n) {
        Option.Some(e) => { return e as i32; }
        Option.None => { return -1; }
    }
}
fn n_some(n: i32) -> i32 {
    match N.from_int(n) {
        Option.Some(e) => { return e as i32; }
        Option.None => { return 1000; }
    }
}
fn n_some_u32(n: u32) -> i32 {
    match N.from_int(n) {
        Option.Some(e) => { return e as i32; }
        Option.None => { return 1000; }
    }
}
fn s_some(n: i32) -> i32 {
    match S.from_int(n) {
        Option.Some(e) => { return e as i32; }
        Option.None => { return 1000; }
    }
}

fn main() -> i32 {
    /* a valid index for a : i32 enum, and a missing one */
    if e_some(1) != 1 { return 1; }
    if e_some(2) != 2 { return 2; }
    if e_some(0) != -1 { return 3; }
    if e_some(3) != -1 { return 4; }
    if e_some_i64(2) != 2 { return 5; }
    if e_some_i64(5000000001) != -1 { return 6; }

    /* a : i8 enum: the check is against the mathematical discriminant, so
       253 (which truncates to -3 as i8) and 261 (5) are not valid indices */
    if n_some(-3) != -3 { return 7; }
    if n_some(5) != 5 { return 8; }
    if n_some(253) != 1000 { return 9; }
    if n_some(261) != 1000 { return 10; }
    if n_some(0) != 1000 { return 11; }

    /* an argument of the narrow type itself, and an unsigned argument
       (a negative discriminant can never equal an unsigned value) */
    var x: i8 = -3;
    var nx: i32 = 0;
    match N.from_int(x) {
        Option.Some(e) => { nx = e as i32; }
        Option.None => { nx = 11; }
    }
    if nx != -3 { return 12; }
    if n_some_u32(5) != 5 { return 13; }
    if n_some_u32(4294967293) != 1000 { return 14; }

    /* a sparse enum needs every discriminant, not a range test */
    if s_some(9) != 9 { return 15; }
    if s_some(2) != 1000 { return 16; }

    /* the exact shape of the report: match directly on the call, both arms */
    var d: i32 = 0;
    match E.from_int(2) {
        Option.Some(e) => { d = e as i32; }
        Option.None => { d = -1; }
    }
    if d != 2 { return 17; }
    var nd: i32 = 0;
    match E.from_int(7) {
        Option.Some(e) => { nd = e as i32; }
        Option.None => { nd = -1; }
    }
    if nd != -1 { return 18; }
    return 0;
}
SC

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/from_int.craft" -o "$TMP/from_int" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/from_int.c
if [ ! -f "$C" ]; then
    bad "no generated C at $C"
    exit 1
fi
if grep -qF 'E600-slice' "$C"; then
    bad "the emitted C carries an E600-slice marker"
    grep -n 'E600-slice' "$C" >&2 || true
else
    pass "the emitted C carries no E600-slice marker"
fi
if grep -q 'static inline sc_T6Option_.* sc_H8from_int.*E(' "$C"; then
    pass "from_int lowers to a generated helper returning Option(E)"
else
    bad "no from_int helper in the emitted C"
    grep -n 'from_int' "$C" >&2 || true
fi

LIB=${CRAFT_RT_LIB:-$(dirname "$CRAFT")}
if [ ! -f "$LIB/libcraft.a" ]; then
    LIB=$SC_ROOT/build
fi
if [ ! -f "$LIB/libcraft.a" ]; then
    bad "no libcraft.a under $LIB (run make -C compiler libcraft)"
    exit 1
fi

cc_list=
for cc in gcc clang; do
    if command -v "$cc" >/dev/null 2>&1; then
        cc_list="$cc_list $cc"
    fi
done
if [ -z "$cc_list" ]; then
    printf 'SKIP ok_enum_from_int: no C compiler on PATH\n'
else
    for cc in $cc_list; do
        rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            "$C" "$LIB/libcraft.a" -o "$TMP/prog_$cc" \
            >"$TMP/cc_$cc.out" 2>"$TMP/cc_$cc.err" || rc=$?
        if [ "$rc" -ne 0 ]; then
            bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc_$cc.err")"
            continue
        fi
        pass "$cc builds the emitted C under -Wpedantic -Werror"
        rc=0
        sc_cmd 30 "$TMP/prog_$cc" >"$TMP/run_$cc.out" 2>"$TMP/run_$cc.err" || rc=$?
        if [ "$rc" -eq 0 ]; then
            pass "$cc program exits 0 (from_int Some/None and narrow range)"
        else
            bad "$cc program exit $rc, wanted 0 (stderr: $(tr '\n' ' ' <"$TMP/run_$cc.err"))"
        fi
    done
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/from_int" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 0 ]; then
        pass "craft-built program exits 0"
    else
        bad "craft-built program exit $rc (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

exit "$fail"
