#!/bin/sh
# Emitted C for if/else, while and `for i in 0..n`.
set -eu
. "$(dirname "$0")/lib.sh"
em_case control
