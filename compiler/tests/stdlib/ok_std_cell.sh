#!/bin/sh
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_cell "$(dirname "$0")/fixtures/ok_std_cell.craft" --exit 0
