#!/bin/sh
# ci.sh — build and test every supported configuration (M0 contract).
#
#   sh ci.sh [--only gcc|clang]
#
# Four configurations: {gcc, clang} x {sanitized debug, optimised}.  Each
# builds from clean in its own build directory and runs `make test`.  One
# configuration uses -j4 to catch missing rule dependencies.  Exits non-zero
# on the first failing configuration; prints one ok/FAIL line per one.
#
# Every configuration tests its own artifacts.  The suite finds the compiler
# through $CRAFT (tests/lib/mode.sh and tests/scripts/lib.sh) and the native
# and stdlib areas need the matching libcraft.a, so the binary and archive
# under $(B) are built first and the environment names them:
# CRAFT=$(B)/craft, CRAFT_RT_LIB=$(B), CRAFT_CC=$cc.  Without this the suite
# would silently run a stale compiler/build/craft built by an earlier `make`.
#
# The native and stdlib areas shell out to `craft build`, which itself runs
# the C compiler.  CRAFT_CC makes that the configuration's compiler instead of
# whichever `cc` happens to be first on PATH; target and binding selection
# stay inside the driver (it resolves target constants itself and only hands
# the C compiler -std, warnings, the runtime include directory and the
# archive), so there are no extra target flags to forward.
#
# The optimised {$cc}-opt configuration additionally runs the native and
# stdlib areas once with `craft build --release`: no sanitizers (-O2), NDEBUG still not
# defined for libcraft.a, and the bounds checks in craft_bounds.c are
# unconditional, so a trapping program must still trap.  A wrapper inserts
# --release for every craft invocation in that pass.

set -u

ONLY=
while [ $# -gt 0 ]; do
    case $1 in
    --only) [ $# -ge 2 ] || { echo "ci: --only needs a compiler" >&2; exit 2; }; shift; ONLY=$1 ;;
    -h|--help) echo "usage: sh ci.sh [--only gcc|clang]"; exit 0 ;;
    *) echo "ci: unknown argument $1" >&2; exit 2 ;;
    esac
    shift
done

ROOT=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$ROOT/.." && pwd)

export ASAN_OPTIONS=detect_leaks=1:quarantine_size_mb=16
export UBSAN_OPTIONS=halt_on_error=1

# Code and tests must not mention plan files.
refs=$(grep -rIl 'docs/plans' "$ROOT/src" "$ROOT/tests" 2>/dev/null || true)
if [ -n "$refs" ]; then
    printf 'FAIL plan references: %s\n' "$(printf '%s' "$refs" | tr '\n' ' ')"
    exit 1
fi

if ! sh "$REPO/spec/check.sh" >"$ROOT/.ci-spec-check.log" 2>&1; then
    printf 'FAIL spec-check\n'
    cat "$ROOT/.ci-spec-check.log"
    rm -f "$ROOT/.ci-spec-check.log"
    exit 1
fi
rm -f "$ROOT/.ci-spec-check.log"

compilers="gcc clang"
if [ -n "$ONLY" ]; then
    compilers=$ONLY
fi

for cc in $compilers; do
    if ! command -v "$cc" >/dev/null 2>&1; then
        printf 'FAIL %s: compiler not found\n' "$cc"
        exit 1
    fi
done

# Logs live in $ROOT/.ci-*.log, one name per configuration, so a run overwrites
# rather than appends.  They are cleared at the start of a run (a run killed
# with SIGKILL leaves them behind) and removed again only when every
# configuration passed: a failing run keeps the log of the failed
# configuration, which is the only copy of the evidence.
rm -f "$ROOT"/.ci-*.log

parallel_done=0
fail=0

for cc in $compilers; do
    for cfg in debug opt; do
        case $cfg in
        debug) opt=-O0; san='-fsanitize=address,undefined -fno-sanitize-recover=all' ;;
        opt)   opt=-O2; san= ;;
        esac
        b=build-ci/$cc-$cfg
        rm -rf "$ROOT/$b"

        if [ "$parallel_done" -eq 0 ]; then
            parallel_done=1
            jobs=-j4
        else
            jobs=
        fi

        cfg_ok=1
        log=$ROOT/.ci-$cc-$cfg.log
        # Build the configuration's compiler and runtime archive before the
        # suite, so the script-mode areas (including the native and stdlib
        # areas) never fall back to a stale compiler/build/craft.
        # shellcheck disable=SC2086
        if ! make -C "$ROOT" B="$b" CC="$cc" OPT="$opt" SAN="$san" $jobs all libcraft \
            >"$log" 2>&1; then
            cfg_ok=0
        fi

        # CRAFT/CRAFT_RT_LIB/CRAFT_CC reach tests/lib/mode.sh, the script-mode
        # helpers and tests/cli; CC is exported to recipes as a command-line
        # variable, so the generated-C checks use the same compiler.
        if [ "$cfg_ok" -eq 1 ]; then
            # shellcheck disable=SC2086
            if ! CRAFT="$ROOT/$b/craft" CRAFT_HOME="$ROOT" CRAFT_RT_LIB="$ROOT/$b" \
                CRAFT_CC="$cc" CRAFT_REPO="$REPO" \
                make -C "$ROOT" B="$b" CC="$cc" OPT="$opt" SAN="$san" $jobs test \
                >>"$log" 2>&1; then
                cfg_ok=0
            fi
        fi

        # Release pass: the optimised configuration runs the native and stdlib
        # areas once more with --release.  The bounds checks are runtime calls, not
        # NDEBUG assertions, so the trapping cases must still trap.
        if [ "$cfg_ok" -eq 1 ] && [ "$cfg" = opt ]; then
            rel=$ROOT/$b/craft-release
            # The wrapper is a shell script, so the compiler's path goes in as
            # one single-quoted word: a path with a space, a '$', a backtick,
            # a '"' or a quote of its own then reaches exec unchanged instead
            # of being re-split or re-expanded by /bin/sh.
            q=$(printf '%s' "$ROOT/$b/craft" | sed "s/'/'\\\\''/g")
            printf "#!/bin/sh\nexec '%s' --release \"\$@\"\n" "$q" >"$rel"
            chmod +x "$rel"
            if ! CRAFT="$rel" CRAFT_HOME="$ROOT" CRAFT_RT_LIB="$ROOT/$b" \
                CRAFT_CC="$cc" CRAFT_REPO="$REPO" sh "$ROOT/tests/run.sh" native stdlib \
                >"$ROOT/.ci-$cc-$cfg-release.log" 2>&1; then
                cfg_ok=0
            fi
        fi

        if [ "$cfg_ok" -eq 1 ]; then
            printf 'ok %s %s\n' "$cc" "$cfg"
        else
            printf 'FAIL %s %s\n' "$cc" "$cfg"
            tail -n 20 "$log"
            for f in "$ROOT/.ci-$cc-$cfg-release.log"; do
                [ -f "$f" ] && tail -n 20 "$f"
            done
            fail=1
            break 2
        fi
    done
done

if [ "$fail" -eq 0 ]; then
    rm -f "$ROOT"/.ci-*.log
else
    for f in "$ROOT"/.ci-*.log; do
        [ -f "$f" ] && printf 'ci: log kept: %s\n' "$f"
    done
fi
exit "$fail"
