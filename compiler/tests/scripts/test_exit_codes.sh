#!/bin/sh
# exit-codes (M2g g36): the three statuses of spec/rules.md D.2 and
# spec/modules-and-tooling.md (Q194):
#
#   0  no error (a clean check or compile, --version, --help, --list-lints);
#   1  at least one error was reported (resolution, parse, type check, a
#      stale interface refused by --no-rebuild);
#   2  a usage error or an I/O failure of the tool itself (an unknown option,
#      no input file, a missing input file, an option value out of range, a
#      plain-text dump asked for under --json, an unimplemented command).
#
# Every case names the wanted status so a regression says which class moved.
set -eu
. "$(dirname "$0")/lib.sh"

SC=$(sc_craft)
sc_need_craft
D=$(sc_scratch exit-codes)
sc_trap_rm "$D"

fail() {
    printf 'FAIL exit-codes: %s\n' "$*" >&2
    exit 1
}

expect_rc() { # expect_rc WANT DESC CMD...
    want=$1
    desc=$2
    shift 2
    _rc=0
    sc_cmd "$SC_TIMEOUT" "$@" >"$D/out" 2>"$D/err" || _rc=$?
    if [ "$_rc" -ne "$want" ]; then
        fail "$desc: exit $_rc, wanted $want: $(tr '\n' ' ' <"$D/err")"
    fi
    printf 'exit %s: %s\n' "$_rc" "$desc"
}

OK=$D/ok.craft
BAD_NAME=$D/bad_name.craft
BAD_PARSE=$D/bad_parse.craft
BAD_TYPE=$D/bad_type.craft
printf 'pub const A: i32 = 1;\nfn main() -> i32 { return A; }\n' >"$OK"
printf 'fn main() -> i32 { return nope; }\n' >"$BAD_NAME"
printf 'fn main( {\n' >"$BAD_PARSE"
printf 'const B: i32 = true;\n' >"$BAD_TYPE"

# --- 0: a clean run -----------------------------------------------------

expect_rc 0 "--version" "$SC" --version
expect_rc 0 "--help" "$SC" --help
expect_rc 0 "--list-lints" "$SC" --list-lints
expect_rc 0 "check of a clean unit" "$SC" check "$OK"
expect_rc 0 "compile of a clean unit" "$SC" compile "$OK"
expect_rc 0 "json check of a clean unit" "$SC" --json check "$OK"

# --- 1: a reported error ------------------------------------------------

expect_rc 1 "unresolved name (E200)" "$SC" check "$BAD_NAME"
grep -q 'E200' "$D/err" || fail "E200 not reported: $(cat "$D/err")"
expect_rc 1 "parse error (E104)" "$SC" check "$BAD_PARSE"
expect_rc 1 "type error (E300)" "$SC" check "$BAD_TYPE"
expect_rc 1 "compile of a unit with an error" "$SC" compile "$BAD_NAME"

STALE=$D/stale
mkdir -p "$STALE"
printf 'pub const A: i32 = 1;\n' >"$STALE/dep.craft"
printf 'include("dep.craft");\nfn f() -> i32 { return A; }\n' >"$STALE/main.craft"
expect_rc 0 "compile writes the imported interface" "$SC" compile "$STALE/main.craft"
printf 'pub const A: i32 = 2;\n' >"$STALE/dep.craft"
expect_rc 1 "stale interface under --no-rebuild (E404)" \
    "$SC" check --no-rebuild "$STALE/main.craft"
grep -q 'E404' "$D/err" || fail "E404 not reported: $(cat "$D/err")"

# --- 2: a usage error or an I/O failure of the tool --------------------

expect_rc 2 "unknown option" "$SC" --no-such-option "$OK"
expect_rc 2 "link without an input file" "$SC" link
expect_rc 2 "check without an input file" "$SC" check
expect_rc 2 "compile without an input file" "$SC" compile
expect_rc 2 "no arguments at all" "$SC"
expect_rc 2 "missing input file" "$SC" check "$D/no-such-file.craft"
expect_rc 2 "--ptr-bits out of range" "$SC" check --ptr-bits 33 "$OK"
grep -q -- '--ptr-bits needs 32 or 64' "$D/err" ||
    fail "--ptr-bits 33 did not name the problem: $(cat "$D/err")"
expect_rc 2 "--fuel negative" "$SC" --fuel -1 check "$OK"
expect_rc 2 "plain-text dump under --json" \
    "$SC" --json check --dump-cinclude "$OK"
expect_rc 2 "plain-text report under --json" \
    "$SC" --json --report compile "$OK"

printf 'exit-codes: ok\n'
