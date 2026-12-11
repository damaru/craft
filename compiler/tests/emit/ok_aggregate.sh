#!/bin/sh
# Emitted C for an aggregate program: a struct literal and field write, an
# enum match with a payload, an array element read and a tuple field read.
set -eu
. "$(dirname "$0")/lib.sh"
em_case aggregate
