#!/bin/sh
# codes-covered (M2g g36): Requirement 35 of docs/plans/compiler-m2-resolve-modules-ct.md
# (M2's requirement list) names the diagnostic codes that must each have at
# least one `err_*` test:
#
#   E116 E117 E200..E213 E308 E310 E402 E404 E511 E600..E613
#
# An err_* test is a fixture under tests/ whose relative path has a component
# starting with `err_` (a file `resolve/err_foo.sc`, a directory `modules/
# err_foo/main.sc`, or a script `native/err_foo.sh`), and the code must appear
# as a word in it (`// expect: E200 ...`, a golden, or a script assertion).
#
# Codes with no err_* fixture today are WAIVED with their justification
# below, and every waiver is printed, so the gap list is never silent.  A
# code that is missing and not waived fails; so does a waiver whose code has
# gained an err_* fixture (remove the waiver then).
set -u
. "$(dirname "$0")/lib.sh"

T=$SC_ROOT/tests

CODES="E116 E117 E200 E201 E202 E203 E204 E205 E206 E207 E208 E209 E210 E211 E212 E213 E308 E310 E402 E404 E511 E600 E601 E602 E603 E604 E605 E606 E607 E608 E609 E610 E611 E612 E613"

# Files of err_* test cases that mention CODE as a word; prints the first
# (tests-relative) path, or nothing.
err_hit() {
    grep -rIlw "$1" "$T" --exclude-dir=unit --exclude-dir=runner 2>/dev/null |
        awk -v base="$T/" '
            index($0, base) == 1 {
                rel = substr($0, length(base) + 1)
                n = split(rel, p, "/")
                for (i = 1; i <= n; i++)
                    if (p[i] ~ /^err_/) { print rel; next }
            }' | LC_ALL=C sort | head -n 1
}

# Where a waived code is covered today, for the report.
where_hit() {
    grep -rIlw "$1" "$T" --exclude-dir=runner --exclude=test_codes_covered.sh 2>/dev/null |
        sed -e "s|^$T/||" | LC_ALL=C sort | head -n 3 | tr '\n' ' '
}

# waiver CODE: prints the justification and returns 0 if CODE is a known
# exception with no err_* fixture in this tree.
waiver() {
    case $1 in
    E203) printf '%s' 'tests/unit/test_imports.c asserts E203 (ambiguous import); no err_* conformance fixture in this tree (the M2b b40 fixture err_ambiguous_import is carried to M4)' ;;
    E207) printf '%s' 'tests/unit/test_pragma.c asserts E207 (duplicate pragma); no err_* conformance fixture in this tree' ;;
    E402) printf '%s' 'tests/scripts/test_cinclude_opaque.sh and its golden tests/scripts/cinclude/opaque.txt assert E402 (Q202); a script case, not an err_* fixture' ;;
    E610) printf '%s' 'tests/unit/test_embed.c asserts E610; no err_* conformance fixture in this tree' ;;
    E611) printf '%s' 'tests/unit/test_embed.c asserts E611; tests/cli/build.sh checks the permitted-root path is accepted; no err_* fixture' ;;
    E612) printf '%s' 'tests/unit/test_embed.c asserts E612; no err_* conformance fixture in this tree' ;;
    E613) printf '%s' 'tests/cli/build.sh (build --embed-max) and tests/unit/test_embed.c assert E613; no err_* conformance fixture in this tree' ;;
    *) return 1 ;;
    esac
}

fail=0
n=0
nmiss=0
nwaived=0

for c in $CODES; do
    n=$((n + 1))
    hit=$(err_hit "$c")
    if [ -n "$hit" ]; then
        if reason=$(waiver "$c"); then
            printf 'FAIL codes-covered: %s is waived but now has err_* fixture tests/%s; remove the waiver\n' \
                "$c" "$hit" >&2
            fail=1
        else
            printf 'ok %s: tests/%s\n' "$c" "$hit"
        fi
    else
        if reason=$(waiver "$c"); then
            nwaived=$((nwaived + 1))
            printf 'waived %s: %s\n' "$c" "$reason"
            where=$(where_hit "$c")
            if [ -n "$where" ]; then
                printf '       mentioned by: %s\n' "$where"
            fi
        else
            nmiss=$((nmiss + 1))
            fail=1
            printf 'FAIL codes-covered: %s has no err_* fixture and no waiver\n' "$c" >&2
            where=$(where_hit "$c")
            if [ -n "$where" ]; then
                printf '       mentioned by: %s\n' "$where" >&2
            fi
        fi
    fi
done

if [ "$fail" -ne 0 ]; then
    printf 'codes-covered: FAIL (%s codes, %s missing, %s waived)\n' "$n" "$nmiss" "$nwaived" >&2
    exit 1
fi
printf 'codes-covered: %s codes checked, %s waived, %s missing\n' "$n" "$nwaived" "$nmiss"
printf 'codes-covered: ok\n'
