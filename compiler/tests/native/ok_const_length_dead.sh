#!/bin/sh
# ISS-194: a function-local `const` used only as an array length is dead C.
#
# ISS-167 (bbc022f) made a function-local `const` a compile-time name, so
# `const N: usize = 16; var b: [N]i32 = [0, ..];` checks and builds: the C
# text spells the extent as the number 16.  The emitter still wrote the C
# variable, `const size_t l_N = ((size_t)16ull);`, which nothing read, and
# the translated-test runner compiles the emitted C with -Werror, so every
# translated test of that shape failed with
#     error: unused variable 'l_N' [-Werror=unused-variable]
# even though `craft check` and `craft build` both passed.  That is why the
# check-mode fixtures missed it: only the C compiler sees a dead declaration.
#
# emit_stmt.c now decides from the HIR whether an emitted expression ever
# names the variable (only a HX_LOCAL/HX_DEF name expression is such a read;
# a type is not part of that tree, so an extent never counts) and omits the
# declaration when nothing reads it.  The set is a whole-function fixpoint,
# because one const's initialiser can read another: `const M: usize = N * 2;`
# read as a length must not keep l_N alive through M's declaration when M's
# declaration is itself dropped.
#
# What must not change: a const that *is* read (return N, var x: i32 = N, an
# index, a condition) keeps its declaration, and a const whose initialiser
# has an effect keeps the effect as a discarded-value statement.
#
# The emitted C is compiled with gcc and clang under -Wpedantic -Werror --
# the failure is a C-level warning, so only a C compiler sees it -- and run.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_const_length)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_const_length_dead: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_const_length_dead: %s\n' "$1" >&2
    fail=1
}

# build_one <name> <source>: $TMP/<name>.sc -> $TMP/b.<name>/<name>.c, rc 0.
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

# want_gone <name> <spelling>: <spelling> must not appear in the emitted C.
want_gone() {
    wg_c=$TMP/b.$1/$1.c
    if [ ! -f "$wg_c" ]; then
        bad "$1: no generated C at $wg_c"
        return
    fi
    if grep -qF "$2" "$wg_c"; then
        bad "$1: '$2' is still declared (the dead const was not dropped)"
        grep -n "$2" "$wg_c" >&2 || true
    else
        pass "$1: '$2' is not declared"
    fi
}

# want_kept <name> <spelling>
want_kept() {
    wk_c=$TMP/b.$1/$1.c
    if [ ! -f "$wk_c" ]; then
        bad "$1: no generated C at $wk_c"
        return
    fi
    if grep -qF "$2" "$wk_c"; then
        pass "$1: '$2' is still declared"
    else
        bad "$1: '$2' is missing from the emitted C"
        sed -n '/^int main/,$p' "$wk_c" >&2 || true
    fi
}

# cc_check <name> and run_exit <name> <wanted>: the C99/C11 -Werror promise,
# and the value the program computes.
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

# --- the reported program: the const is only an extent ---------------------
build_one dead <<'SC'
fn main() -> i32 {
    const N: usize = 16;
    var b: [N]i32 = [0, ..];
    return b[0];
}
SC
want_gone dead 'l_N'
if [ -f "$TMP/b.dead/dead.c" ] && grep -qF 'l_b[16]' "$TMP/b.dead/dead.c"; then
    pass "dead: the extent is still spelled as the folded number"
else
    bad "dead: the array is not declared with its folded extent"
fi
cc_check dead
if [ "$fail" -eq 0 ]; then run_exit dead 0; fi

# --- a const that is read at run time keeps its C variable -----------------
build_one read <<'SC'
fn main() -> i32 {
    const N: usize = 16;
    var b: [N]i32 = [0, ..];
    var x: i32 = N as i32;
    return x + b[0] - 16 + N as i32;
}
SC
want_kept read 'l_N'
cc_check read
if [ "$fail" -eq 0 ]; then run_exit read 16; fi

# --- a nested block's const, and a chain of consts, read only as extents --
build_one chain <<'SC'
fn main() -> i32 {
    const N: usize = 4;
    const M: usize = N * 2;
    var d: [M]i32 = [5, ..];
    var t: i32 = 0;
    {
        const Q: usize = 2;
        var c: [Q]i32 = [3, ..];
        t = c[1] + c[0];
    }
    return d[0] + t - 8;
}
SC
want_gone chain 'l_N'
want_gone chain 'l_M'
want_gone chain 'l_Q'
if [ -f "$TMP/b.chain/chain.c" ] && grep -qF 'l_d[8]' "$TMP/b.chain/chain.c"; then
    pass "chain: the folded extent of the chained const is 8"
else
    bad "chain: the array of the chained const does not have extent 8"
fi
cc_check chain
if [ "$fail" -eq 0 ]; then run_exit chain 0; fi

# --- a chain whose head *is* read keeps every link -------------------------
build_one live <<'SC'
fn main() -> i32 {
    const N: usize = 4;
    const M: usize = N * 2;
    var d: [M]i32 = [0, ..];
    return (M as i32) + d[0] + (N as i32) - 12;
}
SC
want_kept live 'l_N'
want_kept live 'l_M'
cc_check live
if [ "$fail" -eq 0 ]; then run_exit live 0; fi

# --- a dead const whose initialiser has an effect keeps the effect ---------
build_one effect <<'SC'
var G: i32 = 0;
fn bump() -> i32 { unsafe { G = G + 1; return G; } }
fn main() -> i32 {
    const U: i32 = bump();
    return unsafe { G };
}
SC
want_gone effect 'l_U'
if [ -f "$TMP/b.effect/effect.c" ] && grep -qF '(void)(sc_F4bump());' "$TMP/b.effect/effect.c"; then
    pass "effect: the discarded initialiser is still evaluated"
else
    bad "effect: the initialiser of the dropped const is not evaluated"
fi
cc_check effect
if [ "$fail" -eq 0 ]; then run_exit effect 1; fi

exit "$fail"
