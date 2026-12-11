#!/bin/sh
# Emitted C for slice indexing, including the runtime bounds check.
set -eu
. "$(dirname "$0")/lib.sh"
em_case bounds
