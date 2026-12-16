#!/bin/sh
# std-prototype p02: the first stdlib smoke case.
#
# Imports std/meta.sc by its toolchain spelling with no -I flag, checks a
# static_assert evaluated through fields_of, builds and runs the program.
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_meta "$(dirname "$0")/fixtures/ok_std_meta.sc" \
    --exit 0 --out "" --err ""
