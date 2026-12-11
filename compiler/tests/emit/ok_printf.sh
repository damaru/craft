#!/bin/sh
# Emitted C for a cinclude foreign call (printf from stdio.h).
set -eu
. "$(dirname "$0")/lib.sh"
em_case printf
