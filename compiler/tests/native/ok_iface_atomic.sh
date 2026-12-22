#!/bin/sh
# ISS-203: interface writes are atomic, and --sci-dir relative paths cannot
# escape their tree.
#
# The conformance flake root-caused in 6cafa39 was a truncating fopen(): when
# two craft check/build runs shared an imported unit's .sci, one could read
# the other's half-written file.  write_iface (and cmd_compile's copy) now
# write to a unique temporary in the same directory -- mkstemp, because a
# fixed NAME.crafti.tmp would itself be shared by concurrent writers -- and
# rename() it over the target.  This test reproduces the shape that failed
# in round 3: remove the imported unit's .sci, then run 8 concurrent checks
# with one shared --sci-dir for several rounds; every process must exit 0
# and leave no temporary behind.  It also covers the --sci-dir option
# policy: a relative value is resolved once at parse time, and a relative
# value that climbs above the working directory is refused (exit 2).
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_iface_atomic)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_iface_atomic: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_iface_atomic: %s\n' "$1" >&2
    fail=1
}

U=$TMP/u
SCI=$TMP/sci
mkdir -p "$U" "$SCI"
# Enough declarations that each .sci write is large enough for a truncating
# writer to expose a partial file to a concurrent reader.
{
    printf 'pub struct Pair { a: i32, b: i32, c: i32 }\n'
    i=0
    while [ "$i" -lt 600 ]; do
        printf 'pub const K%d: i32 = %d;\n' "$i" "$i"
        i=$((i + 1))
    done
} >"$U/dep.craft"
printf 'use d = include("dep.craft");\nfn main() -> i32 { return 0; }\n' >"$U/main.craft"

# --- part 1: concurrent writers and readers on one shared --sci-dir --------
# Each writer both rebuilds the missing interface (writing it) and then reads
# it back (modules_import), so the 8 processes are writers and readers at
# once, like the 8 concurrent checks that reproduced the flake.
fail_rounds=0
total_failed=0
rounds=8
r=1
while [ "$r" -le "$rounds" ]; do
    rm -f "$SCI/dep.crafti" "$SCI"/dep.crafti.tmp*
    i=0
    while [ "$i" -lt 8 ]; do
        (
            wrc=0
            sc_cmd "$SC_TIMEOUT" "$CRAFT" check --sci-dir "$SCI" \
                "$U/main.craft" >"$TMP/w.$r.$i.out" 2>"$TMP/w.$r.$i.err" \
                || wrc=$?
            printf '%d\n' "$wrc" >"$TMP/w.$r.$i.rc"
        ) &
        i=$((i + 1))
    done
    wait
    round_bad=0
    i=0
    while [ "$i" -lt 8 ]; do
        wrc=$(cat "$TMP/w.$r.$i.rc" 2>/dev/null || printf 'missing')
        if [ "$wrc" != 0 ]; then
            round_bad=$((round_bad + 1))
            bad "round $r writer $i exited $wrc: $(tr '\n' ' ' <"$TMP/w.$r.$i.err")"
        fi
        i=$((i + 1))
    done
    if [ "$round_bad" -ne 0 ]; then
        fail_rounds=$((fail_rounds + 1))
        total_failed=$((total_failed + round_bad))
    fi
    left=$(find "$SCI" -maxdepth 1 -name '*.tmp*' -print 2>/dev/null | wc -l | tr -d ' ')
    if [ "$left" -ne 0 ]; then
        bad "round $r left $left temporary file(s) in --sci-dir"
        ls -la "$SCI" >&2 || true
    fi
    r=$((r + 1))
done
if [ "$fail_rounds" -eq 0 ]; then
    pass "$rounds rounds x 8 concurrent checks all exited 0"
else
    bad "$fail_rounds of $rounds rounds had $total_failed failed checks"
fi
if [ -f "$SCI/dep.crafti" ] && [ ! -e "$SCI/dep.crafti.tmp" ]; then
    pass "the shared --sci-dir holds only the complete interface"
else
    bad "unexpected files after the concurrent rounds"
    ls -la "$SCI" >&2 || true
fi

# --- a failed write leaves no temporary and fails as before ----------------
# A regular file where the --sci-dir's parent should be fails mkdirs and
# mkstemp the same way fopen used to fail (and does so for root too).
: >"$TMP/blocker"
wrc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" check --sci-dir "$TMP/blocker/sci" \
    "$U/main.craft" >"$TMP/bad.out" 2>"$TMP/bad.err" || wrc=$?
if [ "$wrc" -eq 1 ] && grep -q 'cannot write interface' "$TMP/bad.err"; then
    pass "an unwritable interface directory fails with E404 (as before)"
else
    bad "unwritable interface directory exited $wrc: $(tr '\n' ' ' <"$TMP/bad.err")"
fi
if find "$TMP" -name '*.tmp*' -print 2>/dev/null | grep -q .; then
    bad "a failed write leaked a temporary file"
    find "$TMP" -name '*.tmp*' >&2 || true
else
    pass "a failed write leaves no temporary file"
fi

# --- part 2: relative --sci-dir is resolved once; escaping is refused -----
RSCI=$TMP/relsci
(
    cd "$TMP" || exit 2
    sc_cmd "$SC_TIMEOUT" "$CRAFT" check --sci-dir "sub/../relsci" \
        "$U/main.craft" >"$TMP/rel.out" 2>"$TMP/rel.err"
) || rrc=$?
rrc=${rrc:-0}
if [ "$rrc" -eq 0 ] && [ -f "$RSCI/dep.crafti" ]; then
    pass "a relative --sci-dir is resolved and writable"
else
    bad "relative --sci-dir exited $rrc, expected interface at $RSCI/dep.crafti: $(tr '\n' ' ' <"$TMP/rel.err")"
fi

esc=$TMP/esc-$rounds
rrc=0
(
    cd "$TMP" || exit 2
    sc_cmd "$SC_TIMEOUT" "$CRAFT" check --sci-dir "../$(basename "$esc")" \
        "$U/main.craft" >"$TMP/esc.out" 2>"$TMP/esc.err"
) || rrc=$?
if [ "$rrc" -eq 2 ] && grep -q 'climbs out of the working directory' \
    "$TMP/esc.err" && [ ! -e "$esc" ]; then
    pass "a relative --sci-dir that climbs out is a usage error"
else
    bad "escaping --sci-dir exited $rrc (or wrote $(dirname "$TMP")/$(basename "$esc")): $(tr '\n' ' ' <"$TMP/esc.err")"
    rm -rf "$esc"
fi

exit "$fail"
