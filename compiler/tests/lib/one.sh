# one.sh — run one conformance test (testing.md 3, 4, 11).
#
#   sh one.sh AREA_DIR TESTPATH
#
# Prints one result line per run: PASS|FAIL|SKIP area/name[: reason], and for
# a // bindings: test one area/name@VALUE line per value.  Exits 0 unless the
# script itself is broken.

set -u

AREA_DIR=$1
TESTPATH=$2
AREA=$(basename "$AREA_DIR")
LIB=$(cd "$(dirname "$0")" && pwd)
. "$LIB/mode.sh"
. "$LIB/check.sh"
REPO=${CRAFT_REPO:-$(cd "$LIB/../.." && pwd)}

if [ -d "$TESTPATH" ]; then
    ENTRY=$TESTPATH/main.craft
    NAME=$(basename "$TESTPATH")
elif [ "$(basename "$TESTPATH")" = main.craft ]; then
    ENTRY=$TESTPATH
    NAME=$(basename "$(dirname "$TESTPATH")")
else
    ENTRY=$TESTPATH
    NAME=$(basename "$TESTPATH" .craft)
fi
TEST_DIR=$(dirname "$ENTRY")

ROOT_TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-test.XXXXXX") || exit 2
trap 'rm -rf "$ROOT_TMP"' EXIT HUP INT TERM

# --- header -------------------------------------------------------------

HDR0=$ROOT_TMP/hdr0
awk -f "$LIB/hdr.awk" "$ENTRY" >"$HDR0" || exit 2

hdr_get() {
    awk -F'\t' -v k="$1" '$1 == k { print substr($0, index($0, "\t") + 1); exit }' "$HDR0"
}
hdr_all() {
    awk -F'\t' -v k="$1" '$1 == k { print substr($0, index($0, "\t") + 1) }' "$HDR0"
}
hdr_has() {
    awk -F'\t' -v k="$1" '$1 == k { f = 1 } END { exit f ? 0 : 1 }' "$HDR0"
}

RESULT_NAME=$AREA/$NAME

# --- skip and requires --------------------------------------------------

if hdr_has skip; then
    printf 'SKIP %s: %s\n' "$RESULT_NAME" "$(hdr_get skip)"
    exit 0
fi
if requires=$(hdr_all requires) && [ -n "$requires" ]; then
    for u in $requires; do
        if [ ! -f "$REPO/std/$u.craft" ]; then
            printf 'SKIP %s: requires %s\n' "$RESULT_NAME" "$u"
            exit 0
        fi
    done
fi

# --- mode, flags, bindings ---------------------------------------------

MODE=$(hdr_get mode)
if [ -z "$MODE" ]; then
    if [ -f "$AREA_DIR/mode" ]; then
        MODE=$(sed -n '1p' "$AREA_DIR/mode")
    else
        MODE=check
    fi
fi
FLAGS=$(hdr_get flags)
BINDINGS=$(hdr_all bindings)
DUMP=$(hdr_get dump)
GOLDEN=$TEST_DIR/$NAME.$DUMP
if [ "$NAME" = main ]; then
    GOLDEN=$TEST_DIR/main.$DUMP
fi

# --- per-run work -------------------------------------------------------

prepare_tmp() { # prepare_tmp TMP: header plus copied // files:
    TMP=$1
    {
        cat "$HDR0"
        printf '__entry\t%s\n' "$(basename "$ENTRY")"
    } >"$TMP/hdr"
    if files=$(hdr_all files) && [ -n "$files" ]; then
        for f in $files; do
            mkdir -p "$TMP/$(dirname "$f")"
            cp "$TEST_DIR/$f" "$TMP/$f" || return 1
        done
    fi
    return 0
}

check_kind() { # check_kind TMP: dispatch on the test prefix
    case $NAME in
    ok_*|g_*) check_ok "$1" "$1/hdr" ;;
    err_*)  check_err  "$1" "$1/hdr" ;;
    trap_*) check_trap "$1" "$1/hdr" ;;
    *)      printf 'unknown test kind: %s\n' "$NAME"; return 1 ;;
    esac
}

check_golden() { # check_golden TMP
    [ -n "$DUMP" ] || return 0
    if [ "${UPDATE:-0}" = 1 ]; then
        cp "$1/c.out" "$GOLDEN" || return 1
        return 0
    fi
    if [ ! -f "$GOLDEN" ]; then
        printf 'missing golden file %s\n' "$(basename "$GOLDEN")"
        return 1
    fi
    if ! cmp -s "$GOLDEN" "$1/c.out"; then
        printf 'golden mismatch: %s\n' "$(basename "$GOLDEN")"
        return 1
    fi
    return 0
}

run_one() { # run_one SUFFIX [BINDING]: one run, one result line
    SUFFIX=$1
    BINDING=${2:-}
    TMP=$ROOT_TMP/run
    rm -rf "$TMP"
    mkdir -p "$TMP"
    prepare_tmp "$TMP" || { printf 'FAIL %s%s: cannot prepare files\n' "$RESULT_NAME" "$SUFFIX"; return; }

    # shellcheck disable=SC2086
    if [ -n "$BINDING" ]; then
        mode_exec "$MODE" "$ENTRY" "$TMP" $FLAGS --thread-binding="$BINDING"
    else
        # shellcheck disable=SC2086
        mode_exec "$MODE" "$ENTRY" "$TMP" $FLAGS
    fi

    reason=$(check_kind "$TMP")
    rc=$?
    if [ $rc -eq 0 ]; then
        reason=$(check_golden "$TMP") || rc=$?
    fi
    if [ $rc -eq 0 ]; then
        printf 'PASS %s%s\n' "$RESULT_NAME" "$SUFFIX"
    else
        line=$(printf '%s\n' "$reason" | sed -n '1p')
        [ -n "$line" ] || line=failed
        printf 'FAIL %s%s: %s\n' "$RESULT_NAME" "$SUFFIX" "$line"
        if [ "${VERBOSE:-0}" = 1 ]; then
            if [ -s "$TMP/cmd" ]; then
                printf '%s\n' "--- cmd"
                sed 's/^/    /' "$TMP/cmd"
            fi
            for vf in "$TMP/c.out" "$TMP/c.err" "$TMP/p.out" "$TMP/p.err"; do
                [ -s "$vf" ] || continue
                printf '%s\n' "--- $(basename "$vf")"
                sed 's/^/    /' "$vf"
            done
        fi
    fi
}

if [ -n "$BINDINGS" ]; then
    for b in $BINDINGS; do
        run_one "@$b" "$b"
    done
else
    run_one ""
fi

exit 0
