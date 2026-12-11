#!/bin/sh
# ext-tests — all external test areas.  See README.md and survey.md.
exec sh "$(dirname "$0")/../compiler/tests/run.sh" --root "$(cd "$(dirname "$0")" && pwd)" "$@"