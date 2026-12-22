#!/bin/sh
# Runtime checks for APIs added during the spec-review and review-blocker work.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_review_fixes \
    "$(dirname "$0")/fixtures/ok_std_review_fixes.craft" --exit 0 \
    --out "review 42 true"
