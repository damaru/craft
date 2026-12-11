#!/bin/sh
# Emitted C for a match on an enum with no payloads.
set -eu
. "$(dirname "$0")/lib.sh"
em_case match
