#!/bin/sh
# Native slice n3c: a C-level failure is reported against the .sc source.
#
# Craft accepts the program, but the C compiler rejects the emitted C: an
# unused function parameter is a -Wunused-parameter warning and -Werror on
# the cc command line turns it into an error.  Because every emitted function
# is preceded by `#line N "unit.craft"`, the compiler's diagnostic must name the
# .sc file and line, never the generated .c file.  The same build with
# --keep-c proves the mapping is present in the C that was handed to cc.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_cc_diag)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS err_cc_diag: %s\n' "$1"; }
bad() {
    printf 'FAIL err_cc_diag: %s\n' "$1" >&2
    fail=1
}

# The compiler the build uses: --cc wins inside craft, then CRAFT_CC/CC, then
# `cc`.  Passing it explicitly keeps the chosen configuration's compiler.
CCBIN=${CRAFT_CC:-${CC:-cc}}
case $CRAFT in
/*) ;;
*) CRAFT=$(cd "$(dirname "$CRAFT")" 2>/dev/null && pwd)/$(basename "$CRAFT") ;;
esac

cat >"$TMP/diag.craft" <<'EOF'
fn unused(p: i32) -> i32 {
    return 0;
}

fn main() -> i32 {
    return unused(1);
}
EOF

rc=0
( cd "$TMP" && CRAFT_HOME="$SC_ROOT" \
    sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --cc "$CCBIN" --cc-flag=-Werror --keep-c \
    --build-dir build diag.craft -o prog ) \
    >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?

if [ "$rc" -eq 2 ]; then
    pass "build exits 2 (cc rejected the generated C)"
else
    bad "build exited $rc, wanted 2"
fi

if grep -Eq 'diag\.craft:[0-9]+:[0-9]+: (error|warning|fatal error)' "$TMP/build.err"; then
    pass "cc diagnostic names diag.craft with a line and column"
else
    bad "no diag.craft:line:col diagnostic: $(tr '\n' ' ' <"$TMP/build.err")"
fi

if grep -q 'diag\.c:' "$TMP/build.err"; then
    bad "cc diagnostic names the generated .c file: $(tr '\n' ' ' <"$TMP/build.err")"
else
    pass "cc diagnostic never names diag.c"
fi

if grep -q 'unused parameter' "$TMP/build.err"; then
    pass "the error is the unused-parameter warning promoted by -Werror"
else
    bad "unexpected cc error: $(tr '\n' ' ' <"$TMP/build.err")"
fi

if [ ! -e "$TMP/prog" ]; then
    pass "no binary after the cc failure"
else
    bad "a binary was produced despite the cc failure"
fi

# Positive form: the mapping is visible in the C that was kept.
if [ -s "$TMP/build/diag.c" ]; then
    pass "--keep-c leaves diag.c"
else
    bad "no emitted C at $TMP/build/diag.c"
fi

if grep -Eq '#line [0-9]+ "diag\.craft"' "$TMP/build/diag.c"; then
    pass "generated C has #line N \"diag.craft\" directives"
else
    bad "generated C has no diag.craft line directives"
fi

# One directive per function: unused() and main().
nparts=$(grep -Ec '#line [0-9]+ "diag\.craft"' "$TMP/build/diag.c" || true)
if [ "${nparts:-0}" -ge 2 ]; then
    pass "every function has its own line directive ($nparts total)"
else
    bad "only $nparts line directive(s), expected at least 2"
fi

exit "$fail"
