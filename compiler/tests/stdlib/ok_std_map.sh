#!/bin/sh
# Runtime tests for std/map: insertion order, tombstones, removal, capacity,
# borrowed/str lookups, equality, HashSet and drop behavior.
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_map "$(dirname "$0")/fixtures/ok_std_map.craft" --exit 0
