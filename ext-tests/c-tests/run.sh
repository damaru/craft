#!/bin/sh
# c-tests — the c-testsuite ported to Craft.  See README.md.
exec sh "$(dirname "$0")/../../compiler/tests/run.sh" --root "$(cd "$(dirname "$0")/.." && pwd)" c-tests "$@"
