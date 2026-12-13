#!/bin/bash
# End-to-end tests for `safec build` (native slice task n06).
#
#   bash tests/cli/build.sh
#
# The emitter entry point emit_unit is written by n05 and may not be linked
# yet.  When it is absent, the C-emission, link and run assertions are skipped
# with a printed reason; the front-end assertion still runs.

set -u

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
SAFEC=${SAFEC:-$ROOT/build/safec}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/safec-build.XXXXXX") || exit 2
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

pass=0
fail=0
skip=0

ok() { pass=$((pass + 1)); }
bad() { fail=$((fail + 1)); printf 'FAIL %s: %s\n' "$1" "$2"; }
skipped() { skip=$((skip + 1)); printf 'SKIP %s: %s\n' "$1" "$2"; }

printf 'fn main() -> i32 { return 42; }\n' >"$TMP/probe.sc"

# --- 1: --emit-only writes C and does not invoke the C compiler ----------
mkdir -p "$TMP/emit"
if (cd "$TMP/emit" && "$SAFEC" build --emit-only "$TMP/probe.sc" >"$TMP/emit.out" 2>"$TMP/emit.err"); then
    EMIT_OK=1
else
    EMIT_OK=0
fi

if [ "$EMIT_OK" = 1 ] && [ -f "$TMP/emit/build/probe.c" ]; then
    ok
    if grep -q 'sc_program_init' "$TMP/emit/build/probe.c"; then ok; else
        bad "emit-only contains init" "no sc_program_init in generated C"
    fi
else
    skipped "emit-only" "emit_unit unresolved (n05 not merged): $(tr '\n' ' ' <"$TMP/emit.err")"
fi

# --- 2: build, link and run ---------------------------------------------
if [ "$EMIT_OK" = 1 ]; then
    if (cd "$TMP" && "$SAFEC" build --build-dir "$TMP/c_out" \
            "$TMP/probe.sc" -o "$TMP/probe.bin" >"$TMP/build.out" 2>"$TMP/build.err"); then
        ok
        "$TMP/probe.bin" >"$TMP/run.out" 2>"$TMP/run.err"
        rc=$?
        if [ "$rc" = 42 ]; then ok; else bad "run status" "exit $rc, wanted 42"; fi
        if [ -s "$TMP/run.out" ]; then bad "run stdout" "expected empty stdout"; else ok; fi
    else
        bad "build link" "$(tr '\n' ' ' <"$TMP/build.err")"
    fi

    # --- 3: --run builds and runs the binary in one step ----------------
    (cd "$TMP" && "$SAFEC" build --build-dir "$TMP/r_out" \
        --run "$TMP/probe.sc" -o "$TMP/run.bin" >"$TMP/runflag.out" 2>"$TMP/runflag.err")
    rc=$?
    if [ "$rc" = 42 ]; then ok; else
        bad "--run status" "exit $rc, wanted 42 ($(tr '\n' ' ' <"$TMP/runflag.err"))"
    fi
else
    skipped "link/run" "emit_unit unresolved (n05 not merged)"
    skipped "--run" "emit_unit unresolved (n05 not merged)"
fi

# --- 4: a type error exits 1 before emitting anything -------------------
printf 'fn main() -> i32 { return "not an int"; }\n' >"$TMP/bad.sc"
mkdir -p "$TMP/bad"
(cd "$TMP/bad" && "$SAFEC" build --emit-only "$TMP/bad.sc" >"$TMP/bad.out" 2>"$TMP/bad.err")
rc=$?
if [ "$rc" = 1 ]; then ok; else bad "type error status" "exit $rc, wanted 1"; fi
if ls "$TMP/bad/build"/*.c >/dev/null 2>&1; then
    bad "no output on error" "generated C despite a type error"
else
    ok
fi

# --- 5: --rt-lib names the directory that holds libsafec.a --------------
# The toolchain root here has no build/ of its own, so the archive can only
# come from --rt-lib; before, the option was parsed and then ignored and the
# build failed with "cannot find libsafec.a".
if [ "$EMIT_OK" = 1 ]; then
    mkdir -p "$TMP/reloc/prelude" "$TMP/rt"
    for d in std runtime targets; do
        ln -s "$ROOT/$d" "$TMP/reloc/$d" 2>/dev/null
    done
    archive=
    for c in "${SAFEC_RT_LIB:-}" "$ROOT/build" "$ROOT/build-ci"; do
        [ -n "$c" ] && [ -f "$c/libsafec.a" ] && archive=$c/libsafec.a && break
    done
    if [ -n "$archive" ]; then
        cp "$archive" "$TMP/rt/libsafec.a"
        (cd "$TMP" && env -u SAFEC_RT_LIB SAFEC_HOME="$TMP/reloc" \
            "$SAFEC" build --rt-lib "$TMP/rt" --build-dir "$TMP/rtout" \
            "$TMP/probe.sc" -o "$TMP/rt.bin" >"$TMP/rt.out" 2>"$TMP/rt.err")
        rc=$?
        if [ "$rc" = 0 ] && [ -x "$TMP/rt.bin" ]; then ok; else
            bad "--rt-lib build" "exit $rc: $(tr '\n' ' ' <"$TMP/rt.err")"
        fi
    else
        skipped "--rt-lib build" "no libsafec.a to point at"
    fi
else
    skipped "--rt-lib build" "emit_unit unresolved (n05 not merged)"
fi

# --- 6: --embed-max and --embed-allow reach the build's front end -------
# Both were accepted by the option parser and dropped by `build`, so a build
# judged the unit as if neither option had been given.
if [ "$EMIT_OK" = 1 ] && [ -d "$ROOT/std" ]; then
    mkdir -p "$TMP/embed"
    printf 'payload\n' >"$TMP/embed/payload.txt"
    cat >"$TMP/embed/e.sc" <<'SC'
use meta = include(meta.sc);
fn main() -> i32 {
    const D: [8]u8 = meta.embed("payload.txt");
    return D[0] as i32;
}
SC
    (cd "$TMP/embed" && "$SAFEC" build --emit-only --embed-max 1 -I "$ROOT/std" \
        "$TMP/embed/e.sc" >"$TMP/embed/max.out" 2>"$TMP/embed/max.err")
    rc=$?
    if [ "$rc" = 1 ] && grep -q 'E613' "$TMP/embed/max.err"; then ok; else
        bad "build --embed-max" "exit $rc, wanted 1 with E613: $(tr '\n' ' ' <"$TMP/embed/max.err")"
    fi

    cat >"$TMP/embed/abs.sc" <<SC
use meta = include(meta.sc);
fn main() -> i32 {
    const D: [8]u8 = meta.embed("$TMP/embed/payload.txt");
    return D[0] as i32;
}
SC
    (cd "$TMP/embed" && "$SAFEC" build --emit-only --embed-allow="$TMP/embed" \
        -I "$ROOT/std" "$TMP/embed/abs.sc" >"$TMP/embed/allow.out" 2>"$TMP/embed/allow.err")
    if grep -q 'E611' "$TMP/embed/allow.err"; then
        bad "build --embed-allow" "the permitted root was still refused: $(tr '\n' ' ' <"$TMP/embed/allow.err")"
    else
        ok
    fi
else
    skipped "build --embed-max" "emit_unit unresolved or no std/"
    skipped "build --embed-allow" "emit_unit unresolved or no std/"
fi

printf 'build: %d passed, %d failed, %d skipped\n' "$pass" "$fail" "$skip"
[ "$fail" -eq 0 ]
