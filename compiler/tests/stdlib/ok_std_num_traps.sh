#!/bin/sh
# Trap contract of std/num: parse_int_radix demands 2 <= radix && radix <= 36.
set -u
. "$(dirname "$0")/lib.sh"
F="$(dirname "$0")/fixtures"
fail=0
std_case ok_std_num_trap_radix_low "$F/err_std_num_radix_low.craft" --trap --err-has "num.parse_int_radix: radix must be in 2..=36" || fail=1
std_case ok_std_num_trap_radix_high "$F/err_std_num_radix_high.craft" --trap --err-has "num.parse_int_radix: radix must be in 2..=36" || fail=1
exit "$fail"
