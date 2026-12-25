#!/bin/sh
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_numeric_collection_helpers "$(dirname "$0")/fixtures/ok_std_numeric_collection_helpers.craft" --exit 0 --out "ok"
