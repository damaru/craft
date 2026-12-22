#!/bin/sh
# std-prototype p21: a macro uses meta.text_of and meta.column(), and builds
# a Location at its call site (spec/lib/meta.md §5.6, Q153).
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_meta_macro "$(dirname "$0")/fixtures/ok_std_meta_macro.craft" \
    --exit 0 --out "" --err ""
