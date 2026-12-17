#!/bin/sh
# gcc-compile area driver. See README.md.
exec sh "$(dirname "$0")/../../compiler/tests/run.sh" --root "$(cd "$(dirname "$0")/.." && pwd)" gcc-compile "$@"
