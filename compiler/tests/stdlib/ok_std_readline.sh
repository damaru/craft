#!/bin/sh
set -u
. "$(dirname "$0")/lib.sh"
std_case ok_std_readline "$(dirname "$0")/fixtures/ok_std_readline.craft" --stdin 'hello world
' --exit 0
