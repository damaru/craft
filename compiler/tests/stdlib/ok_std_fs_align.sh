#!/bin/sh
# Focused runtime test for spec/lib/fs.md alignment of std/fs.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_fs_align "$(dirname "$0")/fixtures/ok_std_fs_align.craft" \
    --exit 0 --out "fs align ok"
