#!/bin/sh
set -u
. "$(dirname "$0")/lib.sh"
HERE=$(cd "$(dirname "$0")" && pwd)
std_case ok_std_regex "$HERE/fixtures/ok_std_regex.craft" --exit 0 --out "" || exit 1
