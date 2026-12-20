#!/bin/sh
# Differential test: compares srg against system ripgrep on a controlled
# fixture tree (see difftest.py). Usage: sh difftest.sh [-v]
exec python3 "$(dirname "$0")/difftest.py" "$@"
