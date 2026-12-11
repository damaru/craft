#!/bin/sh
# c-tests — the c-testsuite ported to SafeC.  See README.md.
exec sh "$(dirname "$0")/../../compiler/tests/run.sh" --root "$(cd "$(dirname "$0")/.." && pwd)" c-tests "$@"
