#!/bin/sh
# check_prelude.sh - M4p P09: the prelude's freshness and parse gate.
#
#   sh tools/check_prelude.sh          from compiler/, or from anywhere
#
# Three checks, and a non-zero exit if any of them fails, so the script can be
# a test (tests/unit/test_prelude_fresh.c runs it):
#
#   1. prelude/ints.craft is exactly what tools/gen_ints.sh emits;
#   2. prelude/laws.craft is exactly what tools/gen_laws.sh emits from
#      tools/laws.tab;
#   3. every prelude/*.craft parses, with `craft --compiler-unit --parse-only`.
#
# The generated files are committed, so a stale one is a diff, not a rebuild:
# the fix is to run the generator shown in the message.
#
# --compiler-unit is required, not decoration: a bodiless `fn` is an intrinsic
# declaration only in a compiler-provided unit (language §3.1, §13.1, Q147), so
# plain `--parse-only prelude/core.craft` reports E114 for `pub fn Option…ok_or`
# while `--compiler-unit --parse-only` accepts it.  Every unit of prelude/ is
# compiler-provided, c99.craft included.
#
# build/craft comes from `make -C compiler`.  When it is missing the parse
# check is skipped with a message and the script still succeeds: `make test-unit
# ONLY=test_prelude_fresh` builds the unit test, not the driver, and the
# generators are checked with no compiler at all.
#
# The generators are reproducible from the checkout alone (`gen_laws.sh` reads
# tools/laws.tab beside itself), and gen_ints.sh reads TABLE from the
# environment, default `blocked`; the default is what the committed file was
# generated with, so do not set TABLE here.

set -u

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd) || exit 1
cd "$root" || exit 1

craft=${B:-build}/craft
fail=0

work=$(mktemp -d "${TMPDIR:-/tmp}/craft-prelude.XXXXXX") || exit 1
trap 'rm -rf "$work"' EXIT HUP INT TERM

# check_gen FILE GENERATOR: regenerate FILE from GENERATOR and diff.
check_gen() {
    file=$1
    gen=$2

    if ! sh "$gen" >"$work/gen.craft" 2>"$work/gen.err"; then
        printf 'check_prelude: %s failed:\n' "$gen" >&2
        sed 's/^/  /' "$work/gen.err" >&2
        fail=1
        return
    fi
    if ! diff -u "$file" "$work/gen.craft" >"$work/gen.diff"; then
        printf 'check_prelude: %s is stale: regenerate it with `sh %s > %s`\n' \
            "$file" "$gen" "$file" >&2
        sed 's/^/  /' "$work/gen.diff" >&2
        fail=1
    fi
}

check_gen prelude/ints.craft tools/gen_ints.sh
check_gen prelude/laws.craft tools/gen_laws.sh

if [ -x "$craft" ]; then
    for f in prelude/*.craft; do
        if ! "$craft" --compiler-unit --parse-only "$f" >"$work/parse.out" 2>&1; then
            printf 'check_prelude: %s does not parse:\n' "$f" >&2
            sed 's/^/  /' "$work/parse.out" >&2
            fail=1
        fi
    done
else
    printf 'check_prelude: skip parse: %s does not exist (run `make -C compiler`)\n' \
        "$craft"
fi

exit "$fail"
