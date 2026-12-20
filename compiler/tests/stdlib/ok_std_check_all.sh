#!/bin/sh
# Run the per-module compiler check across every compiler/std/*.sc unit in
# check_all.sh (direct checks, no include wrapper; includes poll.sc/proof.sc).
set -u
ROOT=$(cd "$(dirname "$0")/../../.." && pwd)
sh "$ROOT/compiler/tests/stdlib-check/check_all.sh" >/dev/null
