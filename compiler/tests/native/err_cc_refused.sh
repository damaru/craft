#!/bin/sh
# Driver slice: the C-compiler options that break IEEE 754 semantics are
# refused on every command, before any C compiler runs (Q172, E409).
#
# `-ffast-math` lets the C compiler assume there is no NaN and no infinity,
# and `-Ofast` implies it; the C this driver emits relies on both, so a build
# that forwards the flag silently changes the meaning of the program.  The
# set is ccflags.c's, the diagnostic is E409, and the status is 2 - the same
# on `build`, `compile` and `check`, which all accept --cc-flag.
set -u

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
sc_need_craft
# The commands below run from $TMP, so a relative CRAFT must be resolved now.
case $CRAFT in
/*) ;;
*) CRAFT=$(cd "$(dirname "$CRAFT")" 2>/dev/null && pwd)/$(basename "$CRAFT") ;;
esac
TMP=$(sc_scratch native_cc_refused)
sc_trap_rm "$TMP"

fail=0
pass() { printf 'PASS err_cc_refused: %s\n' "$1"; }
bad() {
    printf 'FAIL err_cc_refused: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/ok.craft" <<'EOF'
fn main() -> i32 {
    return 0;
}
EOF

# A stand-in C compiler: it records every run, so a refused flag can be shown
# to have stopped the build before the C compiler was reached.
cat >"$TMP/cc" <<'EOF'
#!/bin/sh
printf '%s\n' "$*" >> "$SC_CC_LOG"
exec "${SC_REAL_CC:-cc}" "$@"
EOF
chmod +x "$TMP/cc"
export SC_CC_LOG="$TMP/cc.args"
SC_REAL_CC=${CRAFT_CC:-${CC:-cc}}
export SC_REAL_CC

rm -f "$SC_CC_LOG"

for flag in -ffast-math -Ofast; do
    for cmd in build compile check; do
        rc=0
        ( cd "$TMP" && CRAFT_HOME="$SC_ROOT" \
            sc_cmd "$SC_TIMEOUT" "$CRAFT" "$cmd" --cc "$TMP/cc" \
            --cc-flag="$flag" ok.craft ) >"$TMP/$cmd.out" 2>"$TMP/$cmd.err" || rc=$?
        if [ "$rc" -eq 2 ]; then
            pass "$cmd --cc-flag=$flag exits 2"
        else
            bad "$cmd --cc-flag=$flag exited $rc, wanted 2: $(tr '\n' ' ' <"$TMP/$cmd.err")"
        fi
        if grep -q "E409" "$TMP/$cmd.err" && grep -qF -- "$flag" "$TMP/$cmd.err"; then
            pass "$cmd --cc-flag=$flag names E409 and the option"
        else
            bad "$cmd --cc-flag=$flag said: $(tr '\n' ' ' <"$TMP/$cmd.err")"
        fi
    done

    if [ -f "$SC_CC_LOG" ] && grep -qF -- "$flag" "$SC_CC_LOG"; then
        bad "--cc-flag=$flag still reached the C compiler"
    else
        pass "--cc-flag=$flag never reaches the C compiler"
    fi
    rm -f "$SC_CC_LOG"
done

# CRAFT_CFLAGS is the second source of a C flag, and it is refused too.
rc=0
( cd "$TMP" && CRAFT_HOME="$SC_ROOT" CRAFT_CFLAGS=-fassociative-math \
    sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --cc "$TMP/cc" ok.craft ) \
    >"$TMP/env.out" 2>"$TMP/env.err" || rc=$?
if [ "$rc" -eq 2 ] && grep -q 'CRAFT_CFLAGS' "$TMP/env.err" && grep -q 'E409' "$TMP/env.err"; then
    pass "CRAFT_CFLAGS=-fassociative-math is refused by name"
else
    bad "CRAFT_CFLAGS refusal exited $rc: $(tr '\n' ' ' <"$TMP/env.err")"
fi

# A flag that keeps the language's guarantees still builds and runs.
rc=0
( cd "$TMP" && CRAFT_HOME="$SC_ROOT" \
    sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --cc "$TMP/cc" --cc-flag=-O2 \
    ok.craft -o prog ) >"$TMP/ok.out" 2>"$TMP/ok.err" || rc=$?
if [ "$rc" -eq 0 ] && grep -qF -- '-O2' "$SC_CC_LOG"; then
    pass "--cc-flag=-O2 is still forwarded and builds"
else
    bad "build --cc-flag=-O2 exited $rc: $(tr '\n' ' ' <"$TMP/ok.err")"
fi
if [ -x "$TMP/prog" ] && "$TMP/prog"; then
    pass "the program built with -O2 runs"
else
    bad "the program built with -O2 did not run"
fi

exit "$fail"
