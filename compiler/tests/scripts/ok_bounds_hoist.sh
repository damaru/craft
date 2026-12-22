#!/bin/sh
# Bounds-check elimination and hoisting (SIR/emitter boundary):
#   - a for i in 0..s.len loop emits no per-element check;
#   - repeated s[base + i] accesses share one hoisted guard, ordered with the
#     base test before the subtraction, and the trap path is marked
#     cold/unreachable;
#   - --f-disable-boundscheck still removes all checks without guards;
#   - hoisted guards trap at the loop condition with the offending index.
set -u
. "$(dirname "$0")/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch bounds)
sc_trap_rm "$TMP"
sc_need_craft
fail=0

bad() {
    printf 'ok_bounds_hoist: %s\n' "$*" >&2
    fail=1
}

emit_only() { # emit_only DIR NAME [FLAGS...]
    _d=$1
    _n=$2
    shift 2
    _rc=0
    ( cd "$_d" && sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit-only \
        --build-dir "$_d/build" "$@" "$_n.craft" ) >"$_d/out" 2>"$_d/err" || _rc=$?
    if [ "$_rc" -ne 0 ]; then
        bad "$_n: build --emit-only exited $_rc: $(tr '\n' ' ' <"$_d/err")"
        return 1
    fi
    return 0
}

build_run() { # build_run DIR NAME: build NAME.craft to DIR/NAME, capture err/rc
    _d=$1
    _n=$2
    _rc=0
    ( cd "$_d" && sc_cmd "$SC_TIMEOUT" "$CRAFT" build --build-dir "$_d/build" \
        -o "$_d/$_n" "$_n.craft" ) >"$_d/build.out" 2>"$_d/build.err" || _rc=$?
    [ "$_rc" -eq 0 ] || { bad "$_n: build exited $_rc"; return 1; }
    _rc=0
    "$_d/$_n" >"$_d/run.out" 2>"$_d/run.err" || _rc=$?
    printf '%s\n' "$_rc" >"$_d/run.rc"
    return 0
}

# --- proven for-range loop emits no index check -------------------------

d=$TMP/proven
mkdir "$d"
cat >"$d/proven.craft" <<'SRC'
pub fn total(s: []u32) -> u32 {
    var acc: u32 = 0;
    for i in 0..s.len {
        acc = acc + s[i];
    }
    return acc;
}
SRC
if emit_only "$d" proven; then
    c=$d/build/proven.c
    [ -s "$c" ] || bad "proven: no generated C"
    if grep -q 'sc_H5index' "$c"; then
        bad "proven: index helper remained in generated C"
    fi
    if grep -q 'sc_trap_bounds' "$c"; then
        bad "proven: unexpected bounds guard in generated C"
    fi
fi

# --- base+extent guard shared by repeated same-slice accesses -----------

d=$TMP/guarded
mkdir "$d"
cat >"$d/guarded.craft" <<'SRC'
pub fn rows(a: []u32, base: usize, n: usize) -> u32 {
    var acc: u32 = 0;
    var i: usize = 0;
    while i < n {
        acc = acc + a[base + i] + a[base + i];
        i = i + 1;
    }
    return acc;
}
SRC
if emit_only "$d" guarded; then
    c=$d/build/guarded.c
    [ -s "$c" ] || bad "guarded: no generated C"
    if grep -q 'sc_H5index' "$c"; then
        bad "guarded: index helper remained in generated C"
    fi
    n=$(grep -c 'sc_trap_bounds(sc_' "$c" 2>/dev/null || true)
    [ "$n" -eq 1 ] || bad "guarded: repeated slice has $n guards, want 1"
    n=$(grep -c 'SC_UNREACHABLE();' "$c" 2>/dev/null || true)
    [ "$n" -eq 1 ] || bad "guarded: trap path lacks SC_UNREACHABLE ($n)"
    gl=$(grep 'SC_UNLIKELY' "$c" 2>/dev/null || true)
    case $gl in
    *'> (uint64_t)((a_1).len) ||'*) ;;
    *) bad "guarded: base comparison not ordered before subtraction: $gl" ;;
    esac
    case $gl in
    *' - (uint64_t)'*) ;;
    *) bad "guarded: subtraction missing from extent guard: $gl" ;;
    esac
fi

# --- --f-disable-boundscheck removes all checks and adds no guards ------

d=$TMP/disabled
mkdir "$d"
cat >"$d/disabled.craft" <<'SRC'
pub fn rows(a: []u32, base: usize, n: usize) -> u32 {
    var acc: u32 = 0;
    var i: usize = 0;
    while i < n {
        acc = acc + a[base + i];
        i = i + 1;
    }
    return acc;
}
SRC
if emit_only "$d" disabled --f-disable-boundscheck; then
    c=$d/build/disabled.c
    [ -s "$c" ] || bad "disabled: no generated C"
    if grep -q 'sc_H5index\|SC_UNLIKELY\|sc_trap_bounds' "$c"; then
        bad "disabled: checks or guards present under --f-disable-boundscheck"
    fi
fi

# --- exact hoisted-guard trap position and message ----------------------

d=$TMP/trap_count
mkdir "$d"
cat >"$d/trap_count.craft" <<'SRC'
fn main() -> i32 {
    var a: [4]u32 = [1, 2, 3, 4];
    const s: []u32 = a[..];
    var acc: u32 = 0;
    var i: usize = 0;
    var n: usize = 6;
    while i < n {
        acc = acc + s[i];
        i = i + 1;
    }
    return acc as i32;
}
SRC
build_run "$d" trap_count
if [ "$(cat "$d/run.rc")" != "134" ]; then
    bad "trap_count: exit $(cat "$d/run.rc"), want 134"
else
    got=$(sed -n '1p' "$d/run.err")
    want='trap_count.craft:7:13: trap: index 4 out of range for length 4'
    [ "$got" = "$want" ] || bad "trap_count: got '$got', want '$want'"
fi

d=$TMP/trap_base
mkdir "$d"
cat >"$d/trap_base.craft" <<'SRC'
fn main() -> i32 {
    var a: [4]u32 = [1, 2, 3, 4];
    const s: []u32 = a[..];
    var acc: u32 = 0;
    var i: usize = 0;
    var base: usize = 6;
    var n: usize = 2;
    while i < n {
        acc = acc + s[base + i];
        i = i + 1;
    }
    return acc as i32;
}
SRC
build_run "$d" trap_base
if [ "$(cat "$d/run.rc")" != "134" ]; then
    bad "trap_base: exit $(cat "$d/run.rc"), want 134"
else
    got=$(sed -n '1p' "$d/run.err")
    want='trap_base.craft:8:13: trap: index 6 out of range for length 4'
    [ "$got" = "$want" ] || bad "trap_base: got '$got', want '$want'"
fi

d=$TMP/trap_extent
mkdir "$d"
cat >"$d/trap_extent.craft" <<'SRC'
fn main() -> i32 {
    var a: [4]u32 = [1, 2, 3, 4];
    const s: []u32 = a[..];
    var acc: u32 = 0;
    var i: usize = 0;
    var base: usize = 2;
    var n: usize = 4;
    while i < n {
        acc = acc + s[base + i];
        i = i + 1;
    }
    return acc as i32;
}
SRC
build_run "$d" trap_extent
if [ "$(cat "$d/run.rc")" != "134" ]; then
    bad "trap_extent: exit $(cat "$d/run.rc"), want 134"
else
    got=$(sed -n '1p' "$d/run.err")
    want='trap_extent.craft:8:13: trap: index 4 out of range for length 4'
    [ "$got" = "$want" ] || bad "trap_extent: got '$got', want '$want'"
fi

# --- empty loop with an out-of-range base must not trap ----------------

d=$TMP/empty
mkdir "$d"
cat >"$d/empty.craft" <<'SRC'
fn main() -> i32 {
    var a: [4]u32 = [1, 2, 3, 4];
    const s: []u32 = a[..];
    var acc: u32 = 0;
    var i: usize = 0;
    var base: usize = 9;
    var n: usize = 0;
    while i < n {
        acc = acc + s[base + i];
        i = i + 1;
    }
    return acc as i32;
}
SRC
build_run "$d" empty
if [ "$(cat "$d/run.rc")" != "0" ]; then
    bad "empty: exit $(cat "$d/run.rc"), want 0"
fi
if [ -s "$d/run.err" ]; then
    bad "empty: unexpected stderr: $(sed -n '1p' "$d/run.err")"
fi

exit "$fail"
