#!/bin/sh
# Focused runtime test for std/num: correct rounding, parse_f32 single
# rounding, ties/edges/long digits, specials, grammar errors and Error messages.
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_num_float "$(dirname "$0")/fixtures/ok_std_num_float.craft" --exit 0 --out ""
