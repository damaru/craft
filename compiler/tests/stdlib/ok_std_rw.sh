#!/bin/sh
# Runtime test for std/rw: SliceReader/SliceWriter, partial/full writes,
# read_exact/write_all/write_str/copy_all, kind numbering and messages,
# and IoErr.from_status / IoErr.from_errno mappings.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_rw "$(dirname "$0")/fixtures/ok_std_rw.craft" \
    --exit 0 --out "rw ok"
