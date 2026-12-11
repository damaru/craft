#!/bin/sh
# clang-c — clang/test C conformance picks ported to SafeC.  See README.md.
exec sh "$(dirname "$0")/../../compiler/tests/run.sh" --root "$(cd "$(dirname "$0")/.." && pwd)" clang-c "$@"