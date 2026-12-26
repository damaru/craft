#!/bin/sh
# run.sh — conformance test driver (testing.md 2, 4, 12).
#
#   sh run.sh [-v] [-j N] [--root DIR] [--update] [--selftest] [AREA[/TEST]...]
#
# Prints one result line per test, sorted by area/name, then the summary line
#   conformance: P passed, F failed, S skipped, X xfail
# and exits 0 iff F = 0 (an XPASS counts as failed).

set -u

LIB=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$LIB/../.." && pwd)
export CRAFT_REPO=${CRAFT_REPO:-$REPO}

ROOT=$LIB
J=1
VERBOSE=0
UPDATE=0
SELFTEST=0
TIMEOUT=${TIMEOUT:-20}
SEL=

usage() {
    cat <<'EOF'
usage: sh run.sh [-v] [-j N] [--root DIR] [--update] [--selftest] [AREA[/TEST]...]
  -v            print captured output after a failing test
  -j N          run up to N tests in parallel (default 1)
  --root DIR    test root (default: this script's directory)
  --update      rewrite // dump: golden files from actual output
  --selftest    run the runner over runner/cases with the stub craft
  AREA[/TEST]   run one area, or one test of an area
EOF
}

while [ $# -gt 0 ]; do
    case $1 in
    -v) VERBOSE=1 ;;
    -j) [ $# -ge 2 ] || { usage >&2; exit 2; }; shift; J=$1 ;;
    --root) [ $# -ge 2 ] || { usage >&2; exit 2; }; shift; ROOT=$1 ;;
    --update) UPDATE=1 ;;
    --selftest) SELFTEST=1 ;;
    -h|--help) usage; exit 0 ;;
    -*) usage >&2; exit 2 ;;
    *) SEL="$SEL $1" ;;
    esac
    shift
done

export VERBOSE UPDATE TIMEOUT
export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1:quarantine_size_mb=16}"

# Prefer RAM-backed tmpfs (/dev/shm) when TMPDIR is unset so test temp dirs
# and the shared interface cache avoid physical disk I/O during CI runs.
if [ -z "${TMPDIR:-}" ] && [ -d /dev/shm ] && [ -w /dev/shm ]; then
    TMPDIR=/dev/shm
    export TMPDIR
fi

WORK=$(mktemp -d "${TMPDIR:-/tmp}/craft-conf.XXXXXX") || exit 2
if [ -z "${CRAFT_CACHE_DIR:-}" ]; then
    CRAFT_CACHE_DIR=$(mktemp -d "${TMPDIR:-/tmp}/craft-cache-conf.XXXXXX") || exit 2
    export CRAFT_CACHE_DIR
    CACHE_TMP=$CRAFT_CACHE_DIR
else
    CACHE_TMP=
fi
trap 'rm -rf "$WORK" ${CACHE_TMP:+"$CACHE_TMP"}' EXIT HUP INT TERM

# --- test discovery -----------------------------------------------------

list_tests() { # list_tests ROOT: "area/name<TAB>path<TAB>area_dir" lines
    for d in "$1"/*; do
        [ -d "$d" ] || continue
        area=$(basename "$d")
        case $area in unit|lib|runner|cli) continue ;; esac
        if [ "$(cat "$d/mode" 2>/dev/null)" = script ]; then
            for p in "$d"/*.sh; do
                [ -f "$p" ] || continue
                [ "$(basename "$p")" = lib.sh ] && continue
                printf '%s/%s\t%s\t%s\n' "$area" "$(basename "$p" .sh)" "$p" "$d"
            done
            continue
        fi
        for p in "$d"/ok_* "$d"/g_* "$d"/err_* "$d"/trap_*; do
            [ -e "$p" ] || continue
            if [ -d "$p" ]; then
                [ -f "$p/main.craft" ] || continue
                name=$(basename "$p")
            else
                case $p in *.craft) name=$(basename "$p" .craft) ;; *) continue ;; esac
            fi
            printf '%s/%s\t%s\t%s\n' "$area" "$name" "$p" "$d"
        done
    done
}

# --- selftest ------------------------------------------------------------

if [ "$SELFTEST" = 1 ]; then
    CASES=${SELFTEST_ROOT:-$LIB/runner/cases}
    FAKE=$LIB/runner/fake_craft
    areas=
    if [ -n "$SEL" ]; then
        areas=$SEL
    else
        for d in "$CASES"/*; do
            [ -d "$d" ] || continue
            areas="$areas $(basename "$d")"
        done
    fi
    failed=0
    for a in $areas; do
        out=$WORK/selftest.$a
        CRAFT=$FAKE sh "$0" --root "$CASES" "$a" >"$out" 2>&1
        exp=$CASES/$a/expected.txt
        if [ -f "$exp" ] && cmp -s "$out" "$exp"; then
            printf 'selftest %s: ok\n' "$a"
        else
            printf 'selftest %s: FAIL\n' "$a"
            diff -u "$exp" "$out" 2>/dev/null | sed -n '3,20p'
            failed=1
        fi
    done
    exit "$failed"
fi

# --- selection and ordering ---------------------------------------------

: >"$WORK/list"
list_tests "$ROOT" >"$WORK/list"

awk -F'\t' -v sel="$SEL" '
BEGIN {
    n = split(sel, s, " ")
    for (i = 1; i <= n; i++) if (s[i] != "") want[s[i]] = 1
}
{
    key = $1; area = key; sub(/\/.*/, "", area)
    if (length(want) == 0 || want[key] || want[area]) print
}' "$WORK/list" | sort >"$WORK/sorted"

# --- one test -----------------------------------------------------------

run_test() { # run_test IDX KEY PATH AREA_DIR
    rt_idx=$1
    rt_key=$2
    rt_path=$3
    rt_area=$4
    if [ "$(cat "$rt_area/mode" 2>/dev/null)" = script ]; then
        # A script passes when it exits 0; its output is kept for -v.
        # Scripts run the compiler and often a C compiler too, so they get a
        # longer budget than a single test.  A script may declare its own with
        # a `# timeout: N` line in its header.
        rt_stmo=$(sed -n '1,20s/^#[[:space:]]*timeout:[[:space:]]*\([0-9][0-9]*\).*/\1/p' \
            "$rt_path" 2>/dev/null | head -n 1)
        [ -n "$rt_stmo" ] || rt_stmo=${SCRIPT_TIMEOUT:-120}
        if command -v timeout >/dev/null 2>&1; then
            timeout "$rt_stmo" sh "$rt_path" >"$WORK/$rt_idx.raw" 2>"$WORK/$rt_idx.err"
        else
            if [ -z "${rt_warned_timeout:-}" ]; then
                printf 'warning: no timeout(1); tests can hang\n' >&2
                rt_warned_timeout=1
            fi
            sh "$rt_path" >"$WORK/$rt_idx.raw" 2>"$WORK/$rt_idx.err"
        fi
        rt_src=$?
        if [ "$rt_src" -eq 124 ] || [ "$rt_src" -eq 143 ]; then
            printf 'FAIL %s: timeout after %ss\n' "$rt_key" "$rt_stmo" \
                >"$WORK/$rt_idx.part"
        elif [ "$rt_src" -eq 0 ]; then
            printf 'PASS %s\n' "$rt_key" >"$WORK/$rt_idx.part"
        else
            printf 'FAIL %s: script exited %s\n' "$rt_key" "$rt_src" \
                >"$WORK/$rt_idx.part"
        fi
        if [ "$rt_src" -ne 0 ] && [ "${VERBOSE:-0}" = 1 ]; then
            {
                printf '%s\n' "--- cmd"
                printf '    sh %s\n' "$rt_path"
                for rt_vf in "$WORK/$rt_idx.raw" "$WORK/$rt_idx.err"; do
                    [ -s "$rt_vf" ] || continue
                    printf '%s\n' "--- $(basename "$rt_vf")"
                    sed 's/^/    /' "$rt_vf"
                done
            } >>"$WORK/$rt_idx.part"
        fi
        return
    fi
    if [ -d "$rt_path" ]; then
        rt_entry=$rt_path/main.craft
    else
        rt_entry=$rt_path
    fi
    rt_tmo=$(awk -f "$LIB/lib/hdr.awk" "$rt_entry" 2>/dev/null |
        awk -F'\t' '$1 == "timeout" { print $2; exit }')
    [ -n "$rt_tmo" ] || rt_tmo=$TIMEOUT

    if command -v timeout >/dev/null 2>&1; then
        timeout "$rt_tmo" sh "$LIB/lib/one.sh" "$rt_area" "$rt_path" \
            >"$WORK/$rt_idx.raw" 2>"$WORK/$rt_idx.err"
    else
        sh "$LIB/lib/one.sh" "$rt_area" "$rt_path" \
            >"$WORK/$rt_idx.raw" 2>"$WORK/$rt_idx.err"
    fi
    rt_rc=$?

    if [ "$rt_rc" -eq 124 ] || [ "$rt_rc" -eq 143 ]; then
        printf 'FAIL %s: timeout\n' "$rt_key" >"$WORK/$rt_idx.part"
        return
    fi

    rt_xf=$(awk -f "$LIB/lib/hdr.awk" "$rt_entry" 2>/dev/null |
        awk -F'\t' '$1 == "xfail" { print substr($0, index($0, "\t") + 1); exit }')
    awk -v xf="$rt_xf" '
    {
        if (xf == "") { print; next }
        if ($1 == "PASS") print "XPASS " $2
        else if ($1 == "FAIL") print "XFAIL " substr($0, 6)
        else print
    }' "$WORK/$rt_idx.raw" >"$WORK/$rt_idx.part"
}

idx=0
while IFS='	' read -r key path adir; do
    [ -n "$key" ] || continue
    idx=$((idx + 1))
    run_test "$idx" "$key" "$path" "$adir" &
    if [ "$J" -gt 1 ] && [ $((idx % J)) -eq 0 ]; then
        wait
    fi
done <"$WORK/sorted"
wait

# --- results ------------------------------------------------------------

pass=0
fail=0
skip=0
xfail=0
i=0
while [ "$i" -lt "$idx" ]; do
    i=$((i + 1))
    [ -f "$WORK/$i.part" ] || continue
    cat "$WORK/$i.part"
done

for f in "$WORK"/*.part; do
    [ -f "$f" ] || continue
    case $(sed -n '1p' "$f") in
    PASS*) pass=$((pass + 1)) ;;
    FAIL*) fail=$((fail + 1)) ;;
    XPASS*) fail=$((fail + 1)) ;;
    XFAIL*) xfail=$((xfail + 1)) ;;
    SKIP*) skip=$((skip + 1)) ;;
    esac
done

printf 'conformance: %d passed, %d failed, %d skipped, %d xfail\n' \
    "$pass" "$fail" "$skip" "$xfail"
# End the log with the failing fixtures themselves: on a long run the
# captured output sits far above the summary, and a sighting must name what
# failed even when only the tail of the log is kept.
if [ "$fail" -gt 0 ]; then
    printf 'conformance: failing tests:\n'
    i=0
    while [ "$i" -lt "$idx" ]; do
        i=$((i + 1))
        [ -f "$WORK/$i.part" ] || continue
        sed -n '/^FAIL\|^XPASS/p' "$WORK/$i.part"
    done
fi
[ "$fail" -eq 0 ]
