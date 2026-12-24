#!/bin/sh
# Runtime coverage for std/os beyond the basic path queries: Args/EnvVars
# Iterator impls, args_from_raw, immutable environment snapshot, unsafe
# c_setenv/c_unsetenv, SignalSet Eq, Signals watch/pending/take/wait/timeout/
# drop/cancellation, and OsEntropy fill/seeding.
set -u
. "$(dirname "$0")/lib.sh"
HERE=$(cd "$(dirname "$0")" && pwd)
CRAFT_OS_TEST_VAR=hello
CRAFT_OS_EMPTY=
CRAFT_OS_EQ=a=b
export CRAFT_OS_TEST_VAR CRAFT_OS_EMPTY CRAFT_OS_EQ
STD_USE_OUT_DIR=1 std_case ok_std_os_api "$HERE/fixtures/ok_std_os_api.craft" \
    --exit 0 || exit 1
STD_USE_OUT_DIR=1 std_case ok_std_os_signals "$HERE/fixtures/ok_std_os_signals.craft" \
    --exit 0
