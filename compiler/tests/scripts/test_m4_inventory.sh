#!/bin/sh
# m4-inventory (M2g g35): every file of experiments/prototype/tests/m4/ is
# accounted for in tests/ct/PORTED.txt.
#
# For each file of the prototype m4 directory, PORTED.txt says either
#
#   ported   <proto-file> <test-path>...   the test exists in this tree, or
#   deferred <proto-file> Mn <reason...>   milestone Mn owns the enforcement.
#
# The script fails when a prototype file is unlisted, when PORTED.txt names a
# file that is not in the prototype tree, when a ported target does not exist,
# when a deferral has no milestone or no reason, or when a file is both ported
# and deferred.  Deferrals are printed so the gap list is visible in every run.
set -eu
. "$(dirname "$0")/lib.sh"

REPO=$(cd "$SC_ROOT/.." && pwd)
M4_REL=experiments/prototype/tests/m4
M4=$REPO/$M4_REL
PORTED=$SC_ROOT/tests/ct/PORTED.txt
WORK=$(sc_scratch m4-inventory)
sc_trap_rm "$WORK"

fail() {
    printf 'FAIL m4-inventory: %s\n' "$*" >&2
    exit 1
}

[ -d "$M4" ] || fail "no prototype directory at $M4_REL"
[ -f "$PORTED" ] || fail "missing compiler/tests/ct/PORTED.txt"

: >"$WORK/listed"
: >"$WORK/ported"
: >"$WORK/deferred"
lineno=0
while IFS= read -r line || [ -n "$line" ]; do
    lineno=$((lineno + 1))
    case $line in
    '' | '#'*) continue ;;
    esac
    set -f
    # shellcheck disable=SC2086
    set -- $line
    set +f
    [ $# -ge 2 ] || fail "PORTED.txt:$lineno: expected '<status> <proto-file> ...'"
    status=$1
    proto=$2
    shift 2
    case $proto in
    "$M4_REL"/*) ;;
    *) fail "PORTED.txt:$lineno: '$proto' is not under $M4_REL/" ;;
    esac
    printf '%s\n' "$proto" >>"$WORK/listed"
    case $status in
    ported)
        [ $# -ge 1 ] || fail "PORTED.txt:$lineno: ported needs at least one test path"
        for t in "$@"; do
            case $t in
            /*) fail "PORTED.txt:$lineno: test path must be repo-relative: $t" ;;
            esac
            if [ ! -f "$REPO/$t" ] && [ ! -d "$REPO/$t" ]; then
                fail "PORTED.txt:$lineno: ported test does not exist: $t"
            fi
        done
        printf '%s %s\n' "$proto" "$*" >>"$WORK/ported"
        ;;
    deferred)
        [ $# -ge 2 ] || fail "PORTED.txt:$lineno: deferred needs a milestone and a reason"
        ms=$1
        shift
        case $ms in
        M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | M9 | M10 | M11 | M12 | M13 | M14) ;;
        *) fail "PORTED.txt:$lineno: deferral milestone '$ms' is not an M<n> milestone" ;;
        esac
        [ -n "$*" ] || fail "PORTED.txt:$lineno: deferred needs a reason"
        printf '%s %s %s\n' "$proto" "$ms" "$*" >>"$WORK/deferred"
        ;;
    *) fail "PORTED.txt:$lineno: unknown status '$status'" ;;
    esac
done <"$PORTED"

# --- every file of m4/ is listed, and nothing else is -----------------

(cd "$REPO" && find "$M4_REL" -type f) | LC_ALL=C sort >"$WORK/actual"
LC_ALL=C sort -u "$WORK/listed" >"$WORK/listed.u"

LC_ALL=C comm -23 "$WORK/actual" "$WORK/listed.u" >"$WORK/missing"
if [ -s "$WORK/missing" ]; then
    fail "prototype file(s) not in PORTED.txt: $(tr '\n' ' ' <"$WORK/missing")"
fi
LC_ALL=C comm -13 "$WORK/actual" "$WORK/listed.u" >"$WORK/unknown"
if [ -s "$WORK/unknown" ]; then
    fail "PORTED.txt names file(s) not in $M4_REL/: $(tr '\n' ' ' <"$WORK/unknown")"
fi

# --- a file is either ported or deferred, never both ------------------

cut -d' ' -f1 "$WORK/ported" | LC_ALL=C sort -u >"$WORK/p"
cut -d' ' -f1 "$WORK/deferred" | LC_ALL=C sort -u >"$WORK/d"
LC_ALL=C comm -12 "$WORK/p" "$WORK/d" >"$WORK/both"
if [ -s "$WORK/both" ]; then
    fail "file(s) both ported and deferred: $(tr '\n' ' ' <"$WORK/both")"
fi

n=$(wc -l <"$WORK/actual" | tr -d ' ')
np=$(wc -l <"$WORK/p" | tr -d ' ')
nd=$(wc -l <"$WORK/d" | tr -d ' ')
printf 'm4-inventory: %s prototype files: %s ported, %s deferred\n' "$n" "$np" "$nd"
while IFS= read -r d; do
    printf 'm4-inventory: deferred: %s\n' "$d"
done <"$WORK/deferred"
printf 'm4-inventory: ok\n'
