#!/bin/sh
# Validation traps and Matches misuse traps of std/cli.
set -u
. "$(dirname "$0")/lib.sh"
F="$(dirname "$0")/fixtures"
fail=0
std_case ok_std_cli_trap_dup_name "$F/err_std_cli_dup_name.craft" --trap --err-has "cli:" || fail=1
std_case ok_std_cli_trap_bad_short "$F/err_std_cli_bad_short.craft" --trap --err-has "cli:" || fail=1
std_case ok_std_cli_trap_req_default "$F/err_std_cli_req_default.craft" --trap --err-has "cli:" || fail=1
std_case ok_std_cli_trap_pos_order "$F/err_std_cli_pos_order.craft" --trap --err-has "cli:" || fail=1
std_case ok_std_cli_trap_help_name "$F/err_std_cli_help_name.craft" --trap --err-has "cli:" || fail=1
std_case ok_std_cli_trap_sub_repeat "$F/err_std_cli_sub_repeat.craft" --trap --err-has "cli:" || fail=1
std_case ok_std_cli_trap_unknown_accessor "$F/err_std_cli_unknown_accessor.craft" --trap --err-has "cli: unknown argument name" || fail=1
std_case ok_std_cli_trap_kind_trap "$F/err_std_cli_kind_trap.craft" --trap --err-has "cli:" || fail=1
exit "$fail"
