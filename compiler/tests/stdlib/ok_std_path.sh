#!/bin/sh
# Runtime test for std/path: host POSIX rules and a Windows-target build
# (separator, drive/UNC/verbatim prefixes, absolute/root, normalization, join).
set -u
. "$(dirname "$0")/lib.sh"
rc=0
STD_USE_OUT_DIR=1 std_case ok_std_path "$(dirname "$0")/fixtures/ok_std_path.craft" \
    --exit 0 --out "path ok=1" || rc=1
D=$(sc_scratch ok_std_path_win)
sc_trap_rm "$D"
sed 's/^os = linux$/os = windows/' "$SC_ROOT/targets/linux-x86_64.target" \
    >"$D/windows.target"
STD_USE_OUT_DIR=1 std_case ok_std_path_windows \
    "$(dirname "$0")/fixtures/ok_std_path_windows.craft" \
    --exit 0 --out "path win ok=1" -- --target="$D/windows.target" || rc=1
rm -rf "$D"
exit "$rc"
