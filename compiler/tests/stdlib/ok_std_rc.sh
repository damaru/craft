#!/bin/sh
# Runtime checks for std/rc: Rc/Weak/Arc/ArcWeak and GC-carrying payloads.
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_rc "$(dirname "$0")/fixtures/ok_std_rc.craft" --exit 0 --out ""
