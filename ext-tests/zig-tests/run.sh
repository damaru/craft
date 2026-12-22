#!/bin/sh
# zig-tests — zig/test behavior and safety fixtures ported to Craft.  See README.md.
exec sh "$(dirname "$0")/../../compiler/tests/run.sh" --root "$(cd "$(dirname "$0")/.." && pwd)" zig-tests "$@"