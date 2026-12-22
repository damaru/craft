#!/bin/sh
# Runtime test for std/path: normalize, join, dirname, basename, extension,
# Path parent/strip_prefix and PathBuf push/set_extension/pop.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_path "$(dirname "$0")/fixtures/ok_std_path.craft" \
    --exit 0 --out "path ok=1"
