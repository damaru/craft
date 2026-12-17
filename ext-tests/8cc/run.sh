#!/bin/sh
# 8cc area driver. See README.md.
exec sh "$(dirname "$0")/../../compiler/tests/run.sh" --root "$(cd "$(dirname "$0")/.." && pwd)" 8cc "$@"
