#!/bin/sh
# Runtime coverage for std/str: NulErr.pos/message, checked CString/CStr.as_str,
# CStr.to_cstring, String Index/IndexRef/PartialOrd/Ord, helpers and edge traps.
set -u
. "$(dirname "$0")/lib.sh"
HERE=$(cd "$(dirname "$0")" && pwd)
STD_USE_OUT_DIR=1 std_case ok_std_str "$HERE/fixtures/ok_std_str.craft" --exit 0 --out "" || exit 1
std_case trap_std_str_split_empty "$HERE/fixtures/trap_std_str_split_empty.craft" --trap || exit 1
std_case trap_std_str_split_once_empty "$HERE/fixtures/trap_std_str_split_once_empty.craft" --trap || exit 1
std_case trap_std_str_index_oob "$HERE/fixtures/trap_std_str_index_oob.craft" --trap
