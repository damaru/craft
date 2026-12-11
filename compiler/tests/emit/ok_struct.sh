#!/bin/sh
# Emitted C for a struct literal, a field write and a tuple field read.
set -eu
. "$(dirname "$0")/lib.sh"
em_case struct
