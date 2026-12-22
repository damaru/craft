#!/bin/sh
# Runtime regression for Vec slice views and AsSlice/AsSliceMut.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_vec_slice_views \
    "$(dirname "$0")/fixtures/ok_std_vec_slice_views.craft" \
    --exit 0 --out "as=4:10:40
r=2:20:30
m=2:200:300
open=2:200:2:40:4
mut=4:400
empty=0:0:0"
