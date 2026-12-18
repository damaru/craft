#!/bin/sh
# Link-map test for the posix OS archive: a program that references one
# binding function pulls exactly that function's object from libsc_os_posix.a
# (spec/bindings.md §1.6; compiler/docs/runtime.md §1).
#
# Usage: sh tests/runtime/test_posix_link.sh
# Environment: B (build directory, default compiler/build), CC (C compiler,
# default cc).  Paths are resolved from this script, so it works from the
# compiler directory, the repository root, or any working directory.

set -u
LC_ALL=C
export LC_ALL

HERE=$(CDPATH= cd "$(dirname "$0")" && pwd) || exit 2
COMPILER=$(CDPATH= cd "$HERE/../.." && pwd) || exit 2
CC=${CC:-cc}

# Resolve the build directory: absolute, relative to the caller, or relative
# to the compiler directory.  A build directory is recognised by its archive.
if [ -n "${B:-}" ]; then
    case $B in
    /*) BUILD=$B ;;
    *)
        if [ -f "$B/rt/libsc_os_posix.a" ]; then
            BUILD=$(CDPATH= cd "$B" && pwd) || exit 2
        else
            BUILD="$COMPILER/$B"
        fi
        ;;
    esac
else
    BUILD="$COMPILER/build"
fi

ARCHIVE="$BUILD/rt/libsc_os_posix.a"
if [ ! -f "$ARCHIVE" ]; then
    printf 'FAIL test_posix_link: missing archive: %s\n' "$ARCHIVE" >&2
    exit 2
fi

TMP=$(mktemp -d "${TMPDIR:-/tmp}/safec-posix-link.XXXXXX") || exit 2
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

cat >"$TMP/main.c" <<'EOF'
#include <stdint.h>
#include "safec_os.h"

int main(void)
{
    return sc_os_pid() == 0u ? 1 : 0;
}
EOF

MAP="$TMP/link.map"
EXE="$TMP/prog"
if ! "$CC" -std=c99 -Wall -Wextra -pedantic -Werror \
    -I"$COMPILER/runtime/include" -I"$COMPILER/runtime/os/posix" \
    "$TMP/main.c" "$ARCHIVE" -Wl,-Map="$MAP" -o "$EXE" \
    >"$TMP/cc.out" 2>&1; then
    printf 'FAIL test_posix_link: link failed\n' >&2
    sed 's/^/  /' "$TMP/cc.out" >&2
    exit 1
fi

if ! "$EXE"; then
    printf 'FAIL test_posix_link: linked program exited nonzero\n' >&2
    exit 1
fi

if [ ! -s "$MAP" ]; then
    printf 'FAIL test_posix_link: link map missing or empty: %s\n' "$MAP" >&2
    exit 1
fi

# The linker map lists every archive member it pulled as
# libsc_os_posix.a(member.o).  One referenced function must pull one member.
members=$(sed -n 's/.*libsc_os_posix\.a(\([^)]*\)).*/\1/p' "$MAP" | sort -u)
if [ "$members" != "sc_os_pid.o" ]; then
    printf 'FAIL test_posix_link: unexpected archive members:\n' >&2
    if [ -z "$members" ]; then
        printf '  (none)\n' >&2
    else
        printf '%s\n' "$members" | sed 's/^/  /' >&2
    fi
    exit 1
fi

exit 0
