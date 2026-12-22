#!/bin/sh
# ISS-190(b): a call in a file-scope initialiser is refused by name.
#
# A local initialiser may contain a call (`int a[2] = { f(1), f(2) };`), but an
# object with static storage duration may only be initialised by a constant
# expression (C99 6.6p7).  Before this fix `craft` accepted
#
#	var g: i32 = f(1);
#
# and emitted `static int32_t g_g = sc_F1f(...)`, which the C compiler then
# rejected with "initializer element is not constant" -- a program the checker
# accepts and the build cannot produce.  The array form was refused, but with
# the generic "global initialiser of 'a' is not lowerable", which names a
# lowering gap that does not exist.
#
# The call renderer now refuses at file scope (cx->indent == 0 outside a
# function body) with an E600-slice message that names the call and the
# constant-expression rule, and emit_global keeps that reason instead of
# replacing it with the generic one.
#
# The fixture drives scalar, array, tuple and struct-field forms, and keeps a
# control: a file-scope aggregate of constants must still build and run, so the
# refusal stays exactly on the call.
set -u

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
sc_need_craft
# The commands below run from $TMP, so a relative CRAFT must be resolved now.
case $CRAFT in
/*) ;;
*) CRAFT=$(cd "$(dirname "$CRAFT")" 2>/dev/null && pwd)/$(basename "$CRAFT") ;;
esac
TMP=$(sc_scratch native_file_scope_call)
sc_trap_rm "$TMP"

fail=0
pass() { printf 'PASS err_file_scope_call: %s\n' "$1"; }
bad() {
    printf 'FAIL err_file_scope_call: %s\n' "$1" >&2
    fail=1
}

check_refusal() { # check_refusal NAME SOURCE
    _name=$1
    printf '%s\n' "$2" >"$TMP/$_name.craft"
    rc=0
    ( cd "$TMP" && CRAFT_HOME="$SC_ROOT" \
        sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/b_$_name" \
        "$_name.craft" -o "$TMP/$_name.bin" ) >"$TMP/$_name.out" 2>"$TMP/$_name.err" || rc=$?
    if [ "$rc" -eq 1 ]; then
        pass "$_name exits 1"
    else
        bad "$_name exited $rc, wanted 1: $(tr '\n' ' ' <"$TMP/$_name.err")"
    fi
    if grep -qF 'E600-slice' "$TMP/$_name.err" &&
        grep -qF "the call to 'f'" "$TMP/$_name.err" &&
        grep -qF 'constant expression (C99 6.6p7)' "$TMP/$_name.err"; then
        pass "$_name names the call and the constant-expression rule"
    else
        bad "$_name said: $(tr '\n' ' ' <"$TMP/$_name.err")"
    fi
    if grep -qF 'is not lowerable' "$TMP/$_name.err"; then
        bad "$_name still reports a generic lowering gap"
    else
        pass "$_name does not report a generic lowering gap"
    fi
    if [ -e "$TMP/$_name.bin" ]; then
        bad "$_name produced a binary"
    else
        pass "$_name produces no binary"
    fi
}

check_refusal scalar '
fn f(x: i32) -> i32 { return x; }
var g: i32 = f(1);
fn main() -> i32 { return unsafe { g }; }
'

check_refusal array '
fn f(x: i32) -> i32 { return x; }
var a: [2]i32 = [f(1), f(2)];
fn main() -> i32 { return unsafe { a[0] }; }
'

check_refusal tuple '
fn f(x: i32) -> i32 { return x; }
var t: ([2]i32, i32) = ([f(1), f(2)], 3);
fn main() -> i32 { return unsafe { t.1 }; }
'

check_refusal struct_field '
struct S { a: [2]i32, n: i32 }
fn f(x: i32) -> i32 { return x; }
var g: S = S { a: [f(1), f(2)], n: 3 };
fn main() -> i32 { return unsafe { g.n }; }
'

# Control: an initialiser built only from constants is still an initialiser
# element constant and must build and run.
cat >"$TMP/const.craft" <<'SC'
struct S { a: [2]i32, n: i32 }
var a: [2]i32 = [4, 5];
var s: S = S { a: [6, 7], n: 8 };
fn main() -> i32 { return unsafe { a[0] + a[1] + s.n }; }
SC
rc=0
( cd "$TMP" && CRAFT_HOME="$SC_ROOT" \
    sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --build-dir "$TMP/b_const" \
    const.craft -o "$TMP/const.bin" ) >"$TMP/const.out" 2>"$TMP/const.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "a file-scope aggregate of constants still builds"
else
    bad "a constant file-scope initialiser exited $rc: $(tr '\n' ' ' <"$TMP/const.err")"
fi
if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/const.bin" >"$TMP/const.run.out" 2>"$TMP/const.run.err" || rc=$?
    if [ "$rc" -eq 17 ]; then
        pass "the constant-initialised program exits 17"
    else
        bad "the constant-initialised program exit $rc, wanted 17"
    fi
fi

exit "$fail"
