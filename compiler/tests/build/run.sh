#!/bin/sh
# End-to-end link tests over hand-written C units and `.crafti` interfaces
# written by `craft compile` through M2's interface writer.
#
#   sh tests/build/run.sh
#
# Cases under link_e2e: a successful link and run, duplicate external C names
# rejected with both units named, and a freestanding program missing its
# platform hook rejected as E406 naming the hook.

set -u

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
CRAFT=${CRAFT:-$ROOT/build/craft}
TIMEOUT=${TIMEOUT:-60}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-build.XXXXXX") || exit 2
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

CRAFT_CC=${CRAFT_CC:-${CC:-cc}}
export CRAFT_CC

pass=0
fail=0
ok() { pass=$((pass + 1)); }
bad() { fail=$((fail + 1)); printf 'FAIL %s: %s\n' "$1" "$2"; }

if [ ! -x "$CRAFT" ]; then
    printf 'build: no craft binary at %s (run: make -C compiler)\n' "$CRAFT" >&2
    exit 2
fi

sc_run() { # sc_run OUT ERR CMD...
    _sr_out=$1
    _sr_err=$2
    shift 2
    if command -v timeout >/dev/null 2>&1; then
        timeout "$TIMEOUT" "$@" >"$_sr_out" 2>"$_sr_err"
    else
        "$@" >"$_sr_out" 2>"$_sr_err"
    fi
}

# --- link succeeds and runs the hand-written C unit ---------------------
mkdir -p "$TMP/ok/sci"
cp "$HERE/link_e2e/ok/hello.craft" "$TMP/ok/hello.craft"
cp "$HERE/link_e2e/ok/hello.c" "$TMP/ok/hello.c"
( cd "$TMP/ok" && sc_run c.out c.err "$CRAFT" compile \
    --sci-dir "$TMP/ok/sci" hello.craft )
rc=$?
if [ "$rc" != 0 ]; then
    bad "compile hello.craft" "exit $rc: $(tr '\n' ' ' <"$TMP/ok/c.err")"
elif [ ! -f "$TMP/ok/sci/hello.crafti" ]; then
    bad "compile hello.craft" "no interface written"
else
    ok
    ( cd "$TMP/ok" && sc_run l.out l.err "$CRAFT" link \
        --out-dir "$TMP/ok/out" sci/hello.crafti hello.c \
        -o "$TMP/ok/out/hello" )
    rc=$?
    if [ "$rc" != 0 ]; then
        bad "link ok" "exit $rc: $(tr '\n' ' ' <"$TMP/ok/l.err")"
    elif [ ! -x "$TMP/ok/out/hello" ]; then
        bad "link ok" "no executable at $TMP/ok/out/hello"
    elif [ -e "$TMP/ok/out/sc_program_init.c" ]; then
        bad "link ok cleanup" "generated sc_program_init.c was not removed"
    else
        ok
        sc_run "$TMP/ok/r.out" "$TMP/ok/r.err" "$TMP/ok/out/hello"
        rc=$?
        if [ "$rc" = 42 ]; then ok; else
            bad "run ok" "exit $rc, wanted 42"
        fi
    fi
fi

# --- enum C-ABI boundary (Q200): Craft and C agree on the layout --------
mkdir -p "$TMP/enum_cabi/sci" "$TMP/enum_cabi/out" "$TMP/enum_cabi/c"
cp "$HERE/enum_cabi/enum.craft" "$TMP/enum_cabi/enum.craft"
cp "$HERE/enum_cabi/cabi.c" "$TMP/enum_cabi/cabi.c"
( cd "$TMP/enum_cabi" && sc_run e.out e.err "$CRAFT" build --emit-only \
    --emit-c --build-dir "$TMP/enum_cabi/c" enum.craft )
rc=$?
if [ "$rc" != 0 ] || [ ! -f "$TMP/enum_cabi/c/enum.c" ]; then
    bad "enum_cabi emit C" "exit $rc: $(tr '\n' ' ' <"$TMP/enum_cabi/e.err")"
else
    ok
    if "$CRAFT_CC" -std=c11 -Wall -Wextra -pedantic -Wno-unknown-pragmas \
        -I "$ROOT/runtime/include" -I "$ROOT/runtime" \
        -c "$TMP/enum_cabi/c/enum.c" -o "$TMP/enum_cabi/out/enum.o" \
        2>"$TMP/enum_cabi/cc.err"; then
        ok
    else
        bad "enum_cabi compile C" "$(tr '\n' ' ' <"$TMP/enum_cabi/cc.err")"
    fi
    ( cd "$TMP/enum_cabi" && sc_run c.out c.err "$CRAFT" compile \
        --sci-dir "$TMP/enum_cabi/sci" enum.craft )
    rc=$?
    if [ "$rc" != 0 ] || [ ! -f "$TMP/enum_cabi/sci/enum.crafti" ]; then
        bad "enum_cabi compile unit" "exit $rc: $(tr '\n' ' ' <"$TMP/enum_cabi/c.err")"
    else
        ok
        ( cd "$TMP/enum_cabi" && sc_run l.out l.err "$CRAFT" link \
            --out-dir "$TMP/enum_cabi/out" sci/enum.crafti \
            "$TMP/enum_cabi/out/enum.o" cabi.c \
            -o "$TMP/enum_cabi/out/enum_cabi" )
        rc=$?
        if [ "$rc" != 0 ]; then
            bad "enum_cabi link" "exit $rc: $(tr '\n' ' ' <"$TMP/enum_cabi/l.err")"
        elif [ ! -x "$TMP/enum_cabi/out/enum_cabi" ]; then
            bad "enum_cabi link output" "no executable written"
        else
            ok
            sc_run "$TMP/enum_cabi/r.out" "$TMP/enum_cabi/r.err" \
                "$TMP/enum_cabi/out/enum_cabi"
            rc=$?
            if [ "$rc" = 0 ] &&
               [ "$(cat "$TMP/enum_cabi/r.out")" = "enum_cabi ok" ]; then
                ok
            else
                bad "enum_cabi run" "exit $rc: $(tr '\n' ' ' <"$TMP/enum_cabi/r.err") $(tr '\n' ' ' <"$TMP/enum_cabi/r.out")"
            fi
        fi
    fi
fi

# --- duplicate external C name names both units -------------------------
mkdir -p "$TMP/dup/sci"
cp "$HERE/link_e2e/dup/dup_a.craft" "$TMP/dup/dup_a.craft"
cp "$HERE/link_e2e/dup/dup_b.craft" "$TMP/dup/dup_b.craft"
cp "$HERE/link_e2e/dup/main.c" "$TMP/dup/main.c"
( cd "$TMP/dup" && sc_run ca.out ca.err "$CRAFT" compile \
    --sci-dir "$TMP/dup/sci" dup_a.craft )
rca=$?
( cd "$TMP/dup" && sc_run cb.out cb.err "$CRAFT" compile \
    --sci-dir "$TMP/dup/sci" dup_b.craft )
rcb=$?
if [ "$rca" != 0 ] || [ "$rcb" != 0 ]; then
    bad "compile duplicate fixtures" "exit $rca/$rcb: $(tr '\n' ' ' <"$TMP/dup/ca.err") $(tr '\n' ' ' <"$TMP/dup/cb.err")"
elif ! grep -q '(@cexports' "$TMP/dup/sci/dup_a.crafti" ||
     ! grep -q '(@cexports' "$TMP/dup/sci/dup_b.crafti"; then
    bad "duplicate fixtures" "compiled interfaces carry no @cexports section"
else
    ok
    ( cd "$TMP/dup" && sc_run l.out l.err "$CRAFT" link \
        --out-dir "$TMP/dup/out" sci/dup_a.crafti sci/dup_b.crafti main.c \
        -o "$TMP/dup/out/dup" )
    rc=$?
    if [ "$rc" != 1 ]; then
        bad "duplicate link status" "exit $rc, wanted 1: $(tr '\n' ' ' <"$TMP/dup/l.err")"
    else
        ok
    fi
    if grep -q 'E406' "$TMP/dup/l.err" &&
       grep -q 'dup_a\.craft' "$TMP/dup/l.err" &&
       grep -q 'dup_b\.craft' "$TMP/dup/l.err"; then
        ok
    else
        bad "duplicate link names both units" "$(tr '\n' ' ' <"$TMP/dup/l.err")"
    fi
    if [ -e "$TMP/dup/out/dup" ]; then
        bad "duplicate link output" "wrote an executable after a failed check"
    else
        ok
    fi
fi

# --- a freestanding program without its platform hook --------------------
mkdir -p "$TMP/hook/sci"
cp "$HERE/link_e2e/hook/hook.craft" "$TMP/hook/hook.craft"
cp "$HERE/link_e2e/hook/hook.c" "$TMP/hook/hook.c"
( cd "$TMP/hook" && sc_run c.out c.err "$CRAFT" compile \
    --sci-dir "$TMP/hook/sci" hook.craft )
rc=$?
if [ "$rc" != 0 ] || [ ! -f "$TMP/hook/sci/hook.crafti" ]; then
    bad "compile hook.craft" "exit $rc: $(tr '\n' ' ' <"$TMP/hook/c.err")"
else
    ok
    ( cd "$TMP/hook" && sc_run l.out l.err "$CRAFT" link \
        --freestanding --out-dir "$TMP/hook/out" sci/hook.crafti hook.c \
        -o "$TMP/hook/out/hook" )
    rc=$?
    if [ "$rc" != 2 ]; then
        bad "missing hook status" "exit $rc, wanted 2: $(tr '\n' ' ' <"$TMP/hook/l.err")"
    else
        ok
    fi
    if grep -q 'E406' "$TMP/hook/l.err" &&
       grep -q 'sc_platform_trap' "$TMP/hook/l.err"; then
        ok
    else
        bad "missing hook names it" "$(tr '\n' ' ' <"$TMP/hook/l.err")"
    fi
    if [ -e "$TMP/hook/out/hook" ]; then
        bad "missing hook output" "wrote an executable after a failed link"
    else
        ok
    fi
fi

# --- case directories with their own driver ---------------------------
# A tests/build/NAME/ directory may carry a run.sh of its own (fp_relax, the
# staleness skeleton).  It is run here with the same craft binary and must
# exit 0; its output is kept for the failure line.
for drv in "$HERE"/*/run.sh; do
    [ -f "$drv" ] || continue
    dname=$(basename "$(dirname "$drv")")
    sc_run "$TMP/drv.out" "$TMP/drv.err" sh "$drv"
    rc=$?
    if [ "$rc" -eq 0 ]; then
        ok
    else
        bad "dir $dname" "exit $rc: $(tr '\n' ' ' <"$TMP/drv.out") $(tr '\n' ' ' <"$TMP/drv.err")"
    fi
done

printf 'build: %d passed, %d failed\n' "$pass" "$fail"
[ "$fail" -eq 0 ]
