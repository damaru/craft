#!/bin/sh
# ISS-196: two emitter paths left a C variable that nothing read, so the
# emitted C failed gcc's and clang's -Werror even though `craft check` and
# `craft build` had passed.
#
#  1. A match whose arms never read the scrutinee temporary -- a wildcard-only
#     `match t { _ => ... }`, or a `_` arm with a guard -- still declared
#     `T sc_m0 = ...;`.  The temporary is now declared only when a pattern
#     test or a binding arm reads it; otherwise the scrutinee is evaluated as
#     `(void)(<scrutinee>);`, so its effects survive and no name is unused.
#  2. A dead function-local `const` with an aggregate-literal initialiser kept
#     its declaration because a brace list has no expression form to discard.
#     It is now discarded as a compound literal cast to void:
#     `(void)((T){ ... });`, whose elements are still evaluated.
#
# Every program is built by `craft build`, the emitted C is compiled by gcc
# and clang under -std=c11 -Wall -Wextra -Wpedantic -Werror, and the program
# runs and must exit with the expected status -- the failure was a C-level
# warning, so only the C compiler sees it, and the run proves the discarded
# expressions still take effect.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_emit_unused_scrutinee)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_emit_unused_scrutinee: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_emit_unused_scrutinee: %s\n' "$1" >&2
    fail=1
}

build_one() {
    bo=$1
    cat >"$TMP/$bo.craft"
    bo_rc=0
    sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/b.$bo" \
        "$TMP/$bo.craft" -o "$TMP/$bo" >"$TMP/$bo.build.out" \
        2>"$TMP/$bo.build.err" || bo_rc=$?
    if [ "$bo_rc" -eq 0 ]; then
        pass "$bo: craft build exits 0"
    else
        bad "$bo: craft build exited $bo_rc: $(tr '\n' ' ' <"$TMP/$bo.build.err")"
    fi
    return 0
}

want_absent() {
    wa_c=$TMP/b.$1/$1.c
    if [ ! -f "$wa_c" ]; then
        bad "$1: no generated C at $wa_c"
        return
    fi
    if grep -qF "$2" "$wa_c"; then
        bad "$1: '$2' is still in the emitted C"
        grep -n "$2" "$wa_c" >&2 || true
    else
        pass "$1: '$2' is not in the emitted C"
    fi
}

want_present() {
    wp_c=$TMP/b.$1/$1.c
    if [ ! -f "$wp_c" ]; then
        bad "$1: no generated C at $wp_c"
        return
    fi
    if grep -qF "$2" "$wp_c"; then
        pass "$1: '$2' is in the emitted C"
    else
        bad "$1: '$2' is missing from the emitted C"
        sed -n '/^int main/,$p' "$wp_c" >&2 || true
    fi
}

cc_check() {
    for cc in gcc clang; do
        command -v "$cc" >/dev/null 2>&1 || continue
        cc_rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            -c "$TMP/b.$1/$1.c" -o "$TMP/$1.$cc.o" >"$TMP/$1.$cc.out" \
            2>"$TMP/$1.$cc.err" || cc_rc=$?
        if [ "$cc_rc" -eq 0 ]; then
            pass "$1: $cc accepts the emitted C under -Wpedantic -Werror"
        else
            bad "$1: $cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/$1.$cc.err")"
        fi
    done
}

run_exit() {
    re_rc=0
    sc_cmd 30 "$TMP/$1" >"$TMP/$1.run.out" 2>"$TMP/$1.run.err" || re_rc=$?
    if [ "$re_rc" -eq "$2" ]; then
        pass "$1: program exits $2"
    else
        bad "$1: program exit $re_rc, wanted $2 (stderr: $(tr '\n' ' ' <"$TMP/$1.run.err"))"
    fi
}

# --- 1a: the reported wildcard-only match ----------------------------------
build_one wild <<'SC'
fn main() -> i32 {
    var t: bool = true;
    match t { _ => { return 0; } }
}
SC
want_absent wild 'sc_m0'
cc_check wild
if [ "$fail" -eq 0 ]; then run_exit wild 0; fi

# --- 1b: the scrutinee's own effect is still evaluated ---------------------
build_one wild_effect <<'SC'
var G: i32 = 0;
fn flag() -> bool { unsafe { G = G + 1; return true; } }
fn main() -> i32 {
    match flag() { _ => { } }
    match flag() { _ => { return unsafe { G }; } }
}
SC
want_absent wild_effect 'sc_m0'
want_present wild_effect '(void)('
cc_check wild_effect
if [ "$fail" -eq 0 ]; then run_exit wild_effect 2; fi

# --- 1c: `_` with a guard, `_` beside tested arms, a binding arm, value ---
build_one wild_mix <<'SC'
fn main() -> i32 {
    var t: bool = true;
    var r: i32 = 0;
    match t { _ if t => { r = r + 1; } _ => { r = r + 100; } }
    match t {
        false => { r = r + 100; },
        _ => { r = r + 2; },
    }
    var v: i32 = match 7 { _ => 4 };
    match 5 { z => { r = r + z; } }
    return r + v;
}
SC
cc_check wild_mix
if [ "$fail" -eq 0 ]; then run_exit wild_mix 12; fi

# --- 2a: the reported dead aggregate const (array literal and tail) -------
build_one agg <<'SC'
fn main() -> i32 {
    const a: [4]i32 = [1, 2, 3, 4];
    const b: [4]i32 = [0, ..];
    var e: [4]i32 = [0, ..];
    return e[0];
}
SC
want_absent agg 'l_a'
want_absent agg 'l_b'
want_present agg '(void)((int32_t [4]){'
cc_check agg
if [ "$fail" -eq 0 ]; then run_exit agg 0; fi

# --- 2b: an aggregate's elements are still evaluated -----------------------
build_one agg_effect <<'SC'
var G: i32 = 0;
fn bump() -> i32 { unsafe { G = G + 1; return 3; } }
fn main() -> i32 {
    const a: [2]i32 = [bump(), 4];
    const p: (i32, i32) = (bump(), 6);
    return unsafe { G };
}
SC
want_absent agg_effect 'l_a'
want_absent agg_effect 'l_p'
want_present agg_effect '(void)(('
cc_check agg_effect
if [ "$fail" -eq 0 ]; then run_exit agg_effect 2; fi

# --- 2c: an aggregate read at run time keeps its declaration --------------
build_one agg_live <<'SC'
fn main() -> i32 {
    const a: [4]i32 = [1, 2, 3, 4];
    const p: (i32, i32) = (5, 6);
    return a[1] + p.1 - 5;
}
SC
want_present agg_live 'l_a'
want_present agg_live 'l_p'
cc_check agg_live
if [ "$fail" -eq 0 ]; then run_exit agg_live 3; fi

exit "$fail"
