#!/bin/sh
# tinycc area driver. See README.md.
exec sh "$(dirname "$0")/../../compiler/tests/run.sh" --root "$(cd "$(dirname "$0")/.." && pwd)" tinycc "$@"
