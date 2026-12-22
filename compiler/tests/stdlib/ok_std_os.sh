#!/bin/sh
# Runtime test for std/os P2 queries: pid, cwd/set_cwd round trip, temp_dir,
# exe_path, hostname and home_dir on the host OS binding.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_os "$(dirname "$0")/fixtures/ok_std_os.craft" \
    --exit 0 --out "os ok"
