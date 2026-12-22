#!/bin/sh
# gcc-torture — gcc.c-torture/execute ported to Craft.  See README.md.
exec sh "$(dirname "$0")/../../compiler/tests/run.sh" --root "$(cd "$(dirname "$0")/.." && pwd)" gcc-torture "$@"