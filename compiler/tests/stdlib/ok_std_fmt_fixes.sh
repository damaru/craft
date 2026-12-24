#!/bin/sh
# Focused runtime test for the std/fmt spec-alignment fixes.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_fmt_fixes \
    "$(dirname "$0")/fixtures/ok_std_fmt_fixes.craft" \
    --exit 0 --out "fmt fixes ok"
