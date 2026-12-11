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
# The native area (§ native slice) compiles SafeC to C, links libsafec.a and
# runs the result.  It runs once, in the first configuration, with that
# configuration's binary (SAFEC), compiler (SAFEC_CC) and runtime archive
# (SAFEC_RT_LIB), so `--only gcc` exercises it with gcc and `--only clang`
# with clang instead of whichever compiler `cc` happens to name.  The other
# configurations skip it on purpose: they would only repeat the same checks.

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

export ASAN_OPTIONS=detect_leaks=1
export UBSAN_OPTIONS=halt_on_error=1

# Code and tests must not mention plan files.
refs=$(grep -rIl 'docs/plans' "$ROOT/src" "$ROOT/tests" 2>/dev/null || true)
if [ -n "$refs" ]; then
    printf 'FAIL plan references: %s\n' "$(printf '%s' "$refs" | tr '\n' ' ')"
    exit 1
fi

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

parallel_done=0
native_done=0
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
        # shellcheck disable=SC2086
        if ! make -C "$ROOT" B="$b" CC="$cc" OPT="$opt" SAN="$san" $jobs test \
            >"$ROOT/.ci-$cc-$cfg.log" 2>&1; then
            cfg_ok=0
        fi

        # The native area needs the runtime archive built with the same
        # compiler and a safec binary that can find it.  SAFEC_RT_LIB points
        # the driver at $(B)/libsafec.a, SAFEC_CC at this configuration's cc.
        if [ "$cfg_ok" -eq 1 ] && [ "$native_done" -eq 0 ]; then
            native_done=1
            if ! { make -C "$ROOT" B="$b" CC="$cc" OPT="$opt" SAN="$san" libsafec &&
                   SAFEC="$ROOT/$b/safec" SAFEC_RT_LIB="$ROOT/$b" \
                   SAFEC_CC="$cc" SAFEC_REPO="$REPO" \
                   sh "$ROOT/tests/run.sh" native; } \
                >"$ROOT/.ci-$cc-$cfg-native.log" 2>&1; then
                cfg_ok=0
            fi
        fi

        if [ "$cfg_ok" -eq 1 ]; then
            printf 'ok %s %s\n' "$cc" "$cfg"
        else
            printf 'FAIL %s %s\n' "$cc" "$cfg"
            tail -n 20 "$ROOT/.ci-$cc-$cfg.log"
            if [ -f "$ROOT/.ci-$cc-$cfg-native.log" ]; then
                tail -n 20 "$ROOT/.ci-$cc-$cfg-native.log"
            fi
            fail=1
            break 2
        fi
    done
done

rm -f "$ROOT"/.ci-*.log
exit "$fail"
