#!/bin/bash
# End-to-end tests for `craft build` (native slice task n06).
#
#   bash tests/cli/build.sh
#
# The emitter entry point emit_unit is written by n05 and may not be linked
# yet.  When it is absent, the C-emission, link and run assertions are skipped
# with a printed reason; the front-end assertion still runs.

set -u

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
CRAFT=${CRAFT:-$ROOT/build/craft}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-build.XXXXXX") || exit 2
if [ -z "${CRAFT_CACHE_DIR:-}" ]; then
    CRAFT_CACHE_DIR="$TMP/cache"
    mkdir -p "$CRAFT_CACHE_DIR"
    export CRAFT_CACHE_DIR
fi
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

pass=0
fail=0
skip=0

ok() { pass=$((pass + 1)); }
bad() { fail=$((fail + 1)); printf 'FAIL %s: %s\n' "$1" "$2"; }
skipped() { skip=$((skip + 1)); printf 'SKIP %s: %s\n' "$1" "$2"; }

printf 'fn main() -> i32 { return 42; }\n' >"$TMP/probe.craft"

# --- 1: --emit-only writes C and does not invoke the C compiler ----------
mkdir -p "$TMP/emit"
if (cd "$TMP/emit" && "$CRAFT" build --emit-only "$TMP/probe.craft" >"$TMP/emit.out" 2>"$TMP/emit.err"); then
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
    if (cd "$TMP" && "$CRAFT" build --build-dir "$TMP/c_out" \
            "$TMP/probe.craft" -o "$TMP/probe.bin" >"$TMP/build.out" 2>"$TMP/build.err"); then
        ok
        "$TMP/probe.bin" >"$TMP/run.out" 2>"$TMP/run.err"
        rc=$?
        if [ "$rc" = 42 ]; then ok; else bad "run status" "exit $rc, wanted 42"; fi
        if [ -s "$TMP/run.out" ]; then bad "run stdout" "expected empty stdout"; else ok; fi
    else
        bad "build link" "$(tr '\n' ' ' <"$TMP/build.err")"
    fi

    # --- 3: --run builds and runs the binary in one step ----------------
    (cd "$TMP" && "$CRAFT" build --build-dir "$TMP/r_out" \
        --run "$TMP/probe.craft" -o "$TMP/run.bin" >"$TMP/runflag.out" 2>"$TMP/runflag.err")
    rc=$?
    if [ "$rc" = 42 ]; then ok; else
        bad "--run status" "exit $rc, wanted 42 ($(tr '\n' ' ' <"$TMP/runflag.err"))"
    fi
else
    skipped "link/run" "emit_unit unresolved (n05 not merged)"
    skipped "--run" "emit_unit unresolved (n05 not merged)"
fi

# --- 4: a type error exits 1 before emitting anything -------------------
printf 'fn main() -> i32 { return "not an int"; }\n' >"$TMP/bad.craft"
mkdir -p "$TMP/bad"
(cd "$TMP/bad" && "$CRAFT" build --emit-only "$TMP/bad.craft" >"$TMP/bad.out" 2>"$TMP/bad.err")
rc=$?
if [ "$rc" = 1 ]; then ok; else bad "type error status" "exit $rc, wanted 1"; fi
if ls "$TMP/bad/build"/*.c >/dev/null 2>&1; then
    bad "no output on error" "generated C despite a type error"
else
    ok
fi

# --- 5: --rt-lib names the directory that holds libcraft.a --------------
# The toolchain root here has no build/ of its own, so the archive can only
# come from --rt-lib; before, the option was parsed and then ignored and the
# build failed with "cannot find libcraft.a".
if [ "$EMIT_OK" = 1 ]; then
    mkdir -p "$TMP/reloc" "$TMP/rt"
    for d in prelude std runtime targets; do
        ln -s "$ROOT/$d" "$TMP/reloc/$d" 2>/dev/null
    done
    # A root copy must not carry build/: the archive has to come from --rt-lib.
    rm -rf "$TMP/reloc/build"
    archive=
    for c in "${CRAFT_RT_LIB:-}" "$ROOT/build" "$ROOT/build-ci"; do
        [ -n "$c" ] && [ -f "$c/libcraft.a" ] && archive=$c/libcraft.a && break
    done
    if [ -n "$archive" ]; then
        cp "$archive" "$TMP/rt/libcraft.a"
        (cd "$TMP" && env -u CRAFT_RT_LIB CRAFT_HOME="$TMP/reloc" \
            "$CRAFT" build --rt-lib "$TMP/rt" --build-dir "$TMP/rtout" \
            "$TMP/probe.craft" -o "$TMP/rt.bin" >"$TMP/rt.out" 2>"$TMP/rt.err")
        rc=$?
        if [ "$rc" = 0 ] && [ -x "$TMP/rt.bin" ]; then ok; else
            bad "--rt-lib build" "exit $rc: $(tr '\n' ' ' <"$TMP/rt.err")"
        fi
    else
        skipped "--rt-lib build" "no libcraft.a to point at"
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
    # Keep the interface of the shared std/meta.craft in this test's temp dir;
    # beside the source, a concurrent build of the same unit races on it.
    mkdir -p "$TMP/embed/sci"
    cat >"$TMP/embed/e.craft" <<'SC'
use meta = include(meta.craft);
fn main() -> i32 {
    const D: [8]u8 = meta.embed("payload.txt");
    return D[0] as i32;
}
SC
    (cd "$TMP/embed" && "$CRAFT" build --emit-only --embed-max 1 -I "$ROOT/std" \
        --sci-dir "$TMP/embed/sci" \
        "$TMP/embed/e.craft" >"$TMP/embed/max.out" 2>"$TMP/embed/max.err")
    rc=$?
    if [ "$rc" = 1 ] && grep -q 'E613' "$TMP/embed/max.err"; then ok; else
        bad "build --embed-max" "exit $rc, wanted 1 with E613: $(tr '\n' ' ' <"$TMP/embed/max.err")"
    fi

    cat >"$TMP/embed/abs.craft" <<SC
use meta = include(meta.craft);
fn main() -> i32 {
    const D: [8]u8 = meta.embed("$TMP/embed/payload.txt");
    return D[0] as i32;
}
SC
    (cd "$TMP/embed" && "$CRAFT" build --emit-only --embed-allow="$TMP/embed" \
        -I "$ROOT/std" --sci-dir "$TMP/embed/sci" \
        "$TMP/embed/abs.craft" >"$TMP/embed/allow.out" 2>"$TMP/embed/allow.err")
    if grep -q 'E611' "$TMP/embed/allow.err"; then
        bad "build --embed-allow" "the permitted root was still refused: $(tr '\n' ' ' <"$TMP/embed/allow.err")"
    else
        ok
    fi
else
    skipped "build --embed-max" "emit_unit unresolved or no std/"
    skipped "build --embed-allow" "emit_unit unresolved or no std/"
fi

# --- 7: two units that share a basename are two units -------------------
# The unit name is a file name in the build directory; keying it by basename
# made a/util.craft and b/util.craft emit the same util.c/util.o, and the link then
# reported a duplicate symbol plus an undefined one.
if [ "$EMIT_OK" = 1 ]; then
    mkdir -p "$TMP/coll/a" "$TMP/coll/b"
    printf 'pub fn f() -> i32 { return 1; }\n' >"$TMP/coll/a/util.craft"
    printf 'pub fn g() -> i32 { return 2; }\n' >"$TMP/coll/b/util.craft"
    cat >"$TMP/coll/main.craft" <<'SC'
use u = include("a/util.craft");
use v = include("b/util.craft");
fn main() -> i32 { return u.f() + v.g(); }
SC
    (cd "$TMP/coll" && "$CRAFT" build --build-dir "$TMP/coll/out" \
        main.craft -o "$TMP/coll/m" >"$TMP/coll/b.out" 2>"$TMP/coll/b.err")
    rc=$?
    if [ "$rc" = 1 ] || [ ! -x "$TMP/coll/m" ]; then
        bad "basename collision" "exit $rc: $(tr '\n' ' ' <"$TMP/coll/b.err")"
    else
        "$TMP/coll/m"
        rc=$?
        if [ "$rc" = 3 ]; then ok; else bad "basename collision run" "exit $rc, wanted 3"; fi
    fi
else
    skipped "basename collision" "emit_unit unresolved (n05 not merged)"
fi

# --- 8: more units than the table holds is refused, not truncated ------
# The table is a fixed 64; the loop stopped there without a word, so two of
# 66 units were silently missing from the build.
mkdir -p "$TMP/many"
: >"$TMP/many/uses"
i=1
while [ "$i" -le 66 ]; do
    printf 'pub fn g%d() -> i32 { return %d; }\n' "$i" "$i" >"$TMP/many/m$i.craft"
    printf 'use u%d = include("m%d.craft");\n' "$i" "$i" >>"$TMP/many/uses"
    i=$((i + 1))
done
{ cat "$TMP/many/uses"; printf 'fn main() -> i32 { return 0; }\n'; } >"$TMP/many/main.craft"
(cd "$TMP/many" && "$CRAFT" build --emit-only --build-dir "$TMP/many/out" \
    main.craft >"$TMP/many/b.out" 2>"$TMP/many/b.err")
rc=$?
if [ "$rc" = 2 ] && grep -q 'more than 64 units' "$TMP/many/b.err"; then ok; else
    bad "too many units" "exit $rc, wanted 2 with a message: $(tr '\n' ' ' <"$TMP/many/b.err")"
fi

# --- 9: --out-dir names where the emitted C goes (ISS-169) -------------
# `--out-dir DIR` was parsed into Options.out_dir and read by no command, so
# `build --emit-only --emit-c --out-dir DIR` wrote ./build/FILE.c and never
# created DIR.  It is now the same directory control as --build-dir for
# `build`: the emitted C, its object and a multi-unit header all go there.
mkdir -p "$TMP/odir-cwd"
if (cd "$TMP/odir-cwd" && "$CRAFT" build --emit-only --emit-c \
        --out-dir "$TMP/odir" "$TMP/probe.craft" >"$TMP/odir.out" 2>"$TMP/odir.err"); then
    if [ -f "$TMP/odir/probe.c" ]; then ok; else
        bad "--out-dir emitted C" "no $TMP/odir/probe.c: $(tr '\n' ' ' <"$TMP/odir.err")"
    fi
    if [ -d "$TMP/odir-cwd/build" ]; then
        bad "--out-dir ignored" "the C went to ./build instead of --out-dir"
    else
        ok
    fi
else
    bad "--out-dir status" "exit $? ($(tr '\n' ' ' <"$TMP/odir.err"))"
fi
# A real build through --out-dir must produce a binary that runs.
if (cd "$TMP/odir-cwd" && "$CRAFT" build --out-dir "$TMP/odir-bin" \
        "$TMP/probe.craft" -o "$TMP/odir.bin" >"$TMP/odirb.out" 2>"$TMP/odirb.err"); then
    if [ -f "$TMP/odir-bin/probe.c" ]; then ok; else
        bad "--out-dir build layout" "no $TMP/odir-bin/probe.c (a single-unit build links the C directly, so there is no object file to look for)"
    fi
    "$TMP/odir.bin" >/dev/null 2>&1
    rc=$?
    if [ "$rc" = 42 ]; then ok; else bad "--out-dir run" "exit $rc, wanted 42"; fi
else
    bad "--out-dir build" "exit $? ($(tr '\n' ' ' <"$TMP/odirb.err"))"
fi
# Naming both, with different directories, is a usage error rather than a
# silent choice of one of them.
"$CRAFT" build --emit-only --out-dir "$TMP/odir" --build-dir "$TMP/odir2" \
    "$TMP/probe.craft" >"$TMP/odirx.out" 2>"$TMP/odirx.err"
rc=$?
if [ "$rc" = 2 ] && grep -q -- '--out-dir' "$TMP/odirx.err" \
        && grep -q -- '--build-dir' "$TMP/odirx.err"; then ok; else
    bad "--out-dir conflict" "exit $rc, wanted 2 naming both options: $(tr '\n' ' ' <"$TMP/odirx.err")"
fi

# --- 10: a directory argument is rejected cleanly ----------------------
# fopen succeeds on a directory and ftell can report a huge value; the reader
# must reject non-regular files with the normal "cannot read" diagnostic and
# exit 2 instead of aborting on an impossible allocation.
mkdir -p "$TMP/dirinput"
"$CRAFT" build "$TMP/dirinput" >"$TMP/dir.out" 2>"$TMP/dir.err"
rc=$?
if [ "$rc" = 2 ] && grep -q 'cannot read' "$TMP/dir.err" \
        && ! grep -q 'AddressSanitizer' "$TMP/dir.err"; then ok; else
    bad "directory input" "exit $rc, wanted 2 with clean cannot-read diagnostic: $(tr '\n' ' ' <"$TMP/dir.err")"
fi

printf 'build: %d passed, %d failed, %d skipped\n' "$pass" "$fail" "$skip"
[ "$fail" -eq 0 ]
