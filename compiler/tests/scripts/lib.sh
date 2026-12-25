# Helpers shared by the script-mode cases (tests/scripts, tests/native, tests/stdlib).
#
#	SCRATCH=$(sc_scratch "name")   fresh temp directory
#	sc_trap_rm "$SCRATCH"          remove it on exit and on signals
#	sc_craft                       path to the craft binary under test
#	sc_need_craft                  exit 2 now if that binary is missing
#	sc_cmd SECS CMD...             run CMD under timeout(1), rc 124 on hang
#
# `sc_scratch` cannot install the cleanup trap itself: it runs inside the
# command-substitution subshell, whose exit would delete the directory before
# the caller ever used it.  The caller owns the trap (`sc_trap_rm`).

set -u

if [ -z "${CRAFT_CACHE_DIR:-}" ]; then
    CRAFT_CACHE_DIR=$(mktemp -d "${TMPDIR:-/tmp}/craft-cache-test.XXXXXX") || exit 2
    export CRAFT_CACHE_DIR
fi

SC_ROOT=$(cd "$(dirname "$0")/../.." && pwd)
SC_CRAFT=${CRAFT:-$SC_ROOT/build/craft}

sc_craft() { printf '%s\n' "$SC_CRAFT"; }

sc_scratch() {
    mktemp -d "${TMPDIR:-/tmp}/craft-$1.XXXXXX" || exit 2
}

sc_trap_rm() {
    _sc_rm=$1
    trap 'rm -rf "$_sc_rm"' EXIT HUP INT TERM
}

# A hung compiler or C compiler must fail the case, not the suite.  The
# runner also wraps each script, but that budget is coarse (the whole
# script); this one bounds a single command so the failure names it.
SC_TIMEOUT=${SC_TIMEOUT:-60}

sc_need_craft() {
    if [ ! -x "$SC_CRAFT" ]; then
        printf 'FAIL: no craft binary at %s (run: make -C compiler)\n' \
            "$SC_CRAFT" >&2
        exit 2
    fi
}

# The cinclude tool is built beside the compiler under test (mk/m2.mk), so a
# script that drives it works in whichever build configuration runs the suite.
sc_cinctool() {
    printf '%s/tools/cinctool\n' "$(dirname "$SC_CRAFT")"
}

sc_need_cinctool() {
    _sc_t=$(sc_cinctool)
    if [ ! -x "$_sc_t" ]; then
        printf 'FAIL: no cinctool binary at %s (run: make -C compiler)\n' \
            "$_sc_t" >&2
        exit 2
    fi
}

# One cinctool run in the normalised form the cinclude goldens compare:
# the fixture directory prefix is dropped from `file=` and summary lines,
# the volatile wall-clock `time_ms` column is removed, and the records are
# sorted so neither the C compiler's -dM order nor a hash order matters.
# stdout and stderr are kept apart behind a fixed marker, because the
# translator's diagnostics (E402) and the summary counts are asserted too.
sc_cinc_case() { # sc_cinc_case MARKER PREFIX ARGS...
    _cc_m=$1
    _cc_p=$2
    shift 2
    _cc_tmp=$(mktemp -d "${TMPDIR:-/tmp}/craft-cinc-case.XXXXXX") || exit 2
    _cc_rc=0
    sc_cmd "$SC_TIMEOUT" "$(sc_cinctool)" "$@" \
        >"$_cc_tmp/out" 2>"$_cc_tmp/err" || _cc_rc=$?
    if [ "$_cc_rc" -ne 0 ]; then
        printf 'FAIL %s: cinctool exited %s: %s\n' "$_cc_m" "$_cc_rc" \
            "$(tail -n 1 "$_cc_tmp/err")" >&2
        rm -rf "$_cc_tmp"
        exit 1
    fi
    printf '%s\n' "$_cc_m"
    sed -e "s|$_cc_p/||g" -e 's/ time_ms=[0-9][0-9]*$//' "$_cc_tmp/out" |
        LC_ALL=C sort
    printf '%s\n' '--- stderr'
    sed -e "s|$_cc_p/||g" -e 's/ time_ms=[0-9][0-9]*$//' "$_cc_tmp/err" |
        LC_ALL=C sort
    rm -rf "$_cc_tmp"
}

# sc_cinc_golden GOT GOLDEN NAME: compare, or rewrite with UPDATE=1.
sc_cinc_golden() {
    _cg_got=$1
    _cg_exp=$2
    _cg_name=$3
    if [ "${UPDATE:-0}" = 1 ]; then
        mkdir -p "$(dirname "$_cg_exp")" && cp "$_cg_got" "$_cg_exp" &&
            printf 'update %s\n' "$_cg_name"
        return
    fi
    if [ ! -f "$_cg_exp" ]; then
        printf 'FAIL %s: missing golden %s\n' "$_cg_name" "$_cg_exp" >&2
        return 1
    fi
    if ! cmp -s "$_cg_exp" "$_cg_got"; then
        printf 'FAIL %s: golden mismatch\n' "$_cg_name" >&2
        diff -u "$_cg_exp" "$_cg_got" | sed -n '1,80p' >&2
        return 1
    fi
    printf '%s: ok\n' "$_cg_name"
}

sc_cmd() { # sc_cmd SECS CMD...
    _sc_t=$1
    shift
    if command -v timeout >/dev/null 2>&1; then
        timeout "$_sc_t" "$@"
    else
        "$@"
    fi
}
