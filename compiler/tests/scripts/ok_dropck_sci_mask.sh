#!/bin/sh
# ISS-705 (Q192/Q207): the may_dangle bitmask of a Drop implementation is
# written into the unit interface and an importer reads it back:
#   - explicit `pragma(may_dangle(T))` on `unsafe implement ... Drop` -> (may-dangle 1)
#   - safe unconstrained drop body -> automatic may_dangle -> (may-dangle 1)
#   - unsafe drop body without the pragma -> no mask (conservative)
# `craft compile` writes the declaring unit's interface from its AST, and a
# second unit `craft check` imports that interface.
set -u
export CRAFT_IN_TREE_SCI=1
. "$(dirname "$0")/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch dropck_sci)
sc_trap_rm "$TMP"
sc_need_craft
fail=0

bad() {
    printf 'ok_dropck_sci_mask: %s\n' "$*" >&2
    fail=1
}

compile_ok() { # compile_ok DIR FILE
    _rc=0
    (cd "$1" && sc_cmd "$SC_TIMEOUT" "$CRAFT" compile "$2" >out 2>err) || _rc=$?
    if [ "$_rc" -ne 0 ]; then
        bad "$1: compile $2 exited $_rc"
        sed 's/^/  /' "$1/err" >&2
    fi
    return "$_rc"
}

# --- explicit pragma ----------------------------------------------------

d=$TMP/explicit
mkdir -p "$d"
cat >"$d/dep.craft" <<'SC'
pub struct Box(T: type) { pub val: T }
fn box_drop(T: type, self: mut(Box(T))) -> void { unsafe { } }
pragma(may_dangle(T))
unsafe implement (T: type) Drop(Box(T)) { const drop = box_drop; }
SC
cat >"$d/main.craft" <<'SC'
include("dep.craft");
struct Holder { b: Box(i32) }
fn main() -> i32 { return 0; }
SC
compile_ok "$d" dep.craft || exit 1
[ "$(head -n 1 "$d/dep.crafti")" = "(sci 3)" ] || bad "explicit: interface version is not 3"
grep -q '(may-dangle 1)' "$d/dep.crafti" || bad "explicit: dep.crafti lacks (may-dangle 1)"
rc=0
(cd "$d" && sc_cmd "$SC_TIMEOUT" "$CRAFT" check main.craft >out 2>err) || rc=$?
[ "$rc" -eq 0 ] || { bad "explicit: importer check failed"; sed 's/^/  /' "$d/err" >&2; }

# --- automatic classification (safe unconstrained body) -----------------

d=$TMP/auto
mkdir -p "$d"
cat >"$d/dep.craft" <<'SC'
pub struct Box(T: type) { pub val: T }
fn box_drop(T: type, self: mut(Box(T))) -> void { }
implement (T: type) Drop(Box(T)) { const drop = box_drop; }
SC
compile_ok "$d" dep.craft || exit 1
grep -q '(may-dangle 1)' "$d/dep.crafti" || bad "auto: dep.crafti lacks (may-dangle 1)"

# --- unsafe body without pragma: conservative, no mask ------------------

d=$TMP/unsafe
mkdir -p "$d"
cat >"$d/dep.craft" <<'SC'
pub struct Box(T: type) { pub val: T }
fn box_drop(T: type, self: mut(Box(T))) -> void { unsafe { } }
implement (T: type) Drop(Box(T)) { const drop = box_drop; }
SC
compile_ok "$d" dep.craft || exit 1
if grep -q 'may-dangle' "$d/dep.crafti"; then
    bad "unsafe: dep.crafti records may-dangle for an unsafe body"
fi

exit "$fail"
