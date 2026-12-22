#!/bin/sh
# Run the per-module compiler check across every compiler/std/*.craft unit in
# check_all.sh (direct checks, no include wrapper; includes poll.craft/proof.craft).
set -u
ROOT=$(cd "$(dirname "$0")/../../.." && pwd)
sh "$ROOT/compiler/tests/stdlib-check/check_all.sh" >/dev/null
