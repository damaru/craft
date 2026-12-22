#!/bin/sh
# stop-after (M2g g36): Requirement 40 -- an M2 test that does not type-check
# still passes in mode `check` with `--stop-after=check`.
#
# `craft check` runs resolve, ct and then the typing stage (M3's `typeck`
# plugin).  `--stop-after=check` stops after the check stage; `--stop-after=ct`
# stops after ct; `--stop-after=resolve` after resolve.  Only an absent or
# `typeck` value lets the type checker run.
#
# The fixture below resolves cleanly but fails type checking (a bool for an
# i32 const).  Asserted:
#   1. direct `check --stop-after=check` accepts it (exit 0, no diagnostics)
#      and `check` without the flag rejects it with E300 (exit 1);
#   2. `--stop-after=resolve` and `--stop-after=ct` accept it too, and
#      `--stop-after=typeck` rejects it like the default;
#   3. a genuine M2 error is still reported under `--stop-after=check`;
#   4. the conformance runner in mode `check` passes the fixture when it
#      carries `// flags: --stop-after=check` (this is the `// flags:`
#      route the M2 areas use through tests/lib/mode.sh).
set -eu
. "$(dirname "$0")/lib.sh"

SC=$(sc_craft)
sc_need_craft
D=$(sc_scratch stop-after)
sc_trap_rm "$D"

fail() {
    printf 'FAIL stop-after: %s\n' "$*" >&2
    exit 1
}

run_rc() { # run_rc WANT DESC CMD...; leaves output in $D/out and $D/err
    want=$1
    desc=$2
    shift 2
    _rc=0
    sc_cmd "$SC_TIMEOUT" "$@" >"$D/out" 2>"$D/err" || _rc=$?
    [ "$_rc" -eq "$want" ] ||
        fail "$desc: exit $_rc, wanted $want: $(tr '\n' ' ' <"$D/err") $(tr '\n' ' ' <"$D/out")"
}

NOTYPE=$D/notype.craft
printf 'const level: i32 = true;\nfn main() -> i32 { return 0; }\n' >"$NOTYPE"

# --- 1/2. the stages ----------------------------------------------------

run_rc 0 "check --stop-after=check accepts an M2-valid unit that does not type-check" \
    "$SC" --json check --stop-after=check "$NOTYPE"
if [ -s "$D/out" ]; then
    fail "check --stop-after=check emitted diagnostics: $(cat "$D/out")"
fi
if [ -s "$D/err" ]; then
    fail "check --stop-after=check wrote stderr: $(cat "$D/err")"
fi

run_rc 1 "check without --stop-after runs the type checker" \
    "$SC" --json check "$NOTYPE"
grep -q 'E300' "$D/out" ||
    fail "plain check did not report E300: $(cat "$D/out")$(cat "$D/err")"

run_rc 1 "check --stop-after=typeck runs the type checker" \
    "$SC" --json check --stop-after=typeck "$NOTYPE"
grep -q 'E300' "$D/out" ||
    fail "--stop-after=typeck did not report E300: $(cat "$D/out")"

run_rc 0 "check --stop-after=resolve accepts it" \
    "$SC" --json check --stop-after=resolve "$NOTYPE"
run_rc 0 "check --stop-after=ct accepts it" \
    "$SC" --json check --stop-after=ct "$NOTYPE"

# --- 3. M2 errors are still errors under --stop-after=check ------------

BAD=$D/bad_m2.craft
printf 'const level: i32 = nope;\n' >"$BAD"
run_rc 1 "check --stop-after=check still reports M2 errors" \
    "$SC" --json check --stop-after=check "$BAD"
grep -q 'E200' "$D/out" ||
    fail "check --stop-after=check did not report E200: $(cat "$D/out")$(cat "$D/err")"

# --- 4. the conformance runner, mode `check` ---------------------------

ROOT=$D/root
mkdir -p "$ROOT/m2g"
printf 'check\n' >"$ROOT/m2g/mode"
cat >"$ROOT/m2g/ok_notype.craft" <<'FIX'
// flags: --stop-after=check
// An M2 fixture that resolves but does not type-check (the bool for an i32
// const is an E300 in the type checking stage).  In mode `check` with
// --stop-after=check the M2 pipeline stops before typing, so the case passes.
const level: i32 = true;
fn main() -> i32 { return 0; }
FIX

CRAFT=$SC
export CRAFT
_rc=0
sc_cmd "$SC_TIMEOUT" sh "$SC_ROOT/tests/run.sh" --root "$ROOT" m2g \
    >"$D/run.out" 2>"$D/run.err" || _rc=$?
[ "$_rc" -eq 0 ] ||
    fail "runner exited $_rc: $(cat "$D/run.out") $(cat "$D/run.err")"
grep -q '^PASS m2g/ok_notype' "$D/run.out" ||
    fail "runner did not pass m2g/ok_notype: $(cat "$D/run.out")"
grep -q 'conformance: 1 passed, 0 failed' "$D/run.out" ||
    fail "runner summary is not 1 passed: $(cat "$D/run.out")"

printf 'stop-after: ok\n'
