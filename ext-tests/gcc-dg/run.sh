#!/bin/sh
# gcc-dg — selected gcc.dg cases (cpp, format) ported to SafeC.  See README.md.
exec sh "$(dirname "$0")/../../compiler/tests/run.sh" --root "$(cd "$(dirname "$0")/.." && pwd)" gcc-dg "$@"