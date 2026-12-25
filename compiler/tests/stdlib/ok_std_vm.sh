#!/bin/sh
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_vm "$(dirname "$0")/fixtures/ok_std_vm.craft" --exit 0
