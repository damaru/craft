#!/bin/sh
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_rawptr_range "$(dirname "$0")/fixtures/ok_std_rawptr_range.craft" --exit 0
