#!/bin/sh
# Focused math correctness assertions under both bindings.
set -u
. "$(dirname "$0")/lib.sh"
F="$(dirname "$0")/fixtures/ok_std_math_fixes.craft"
fail=0
std_case ok_std_math_fixes_system "$F" --exit 0 --out "" || fail=1
std_case ok_std_math_fixes_core "$F" --exit 0 --out "" -- --math-binding=core-math || fail=1
exit "$fail"
