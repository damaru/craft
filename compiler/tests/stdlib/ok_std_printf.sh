#!/bin/sh
# Runtime test for compile-time io.printf/eprintf/fprintf and FmtSpec float
# precision/width/flags on top of std/fmt.
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_printf "$(dirname "$0")/fixtures/ok_std_printf.craft" \
    --exit 0 \
    --out "$(printf 'hello 42 7 8 9 ff FF 10 101 %% ok Z\nf: 1.500 3.141592654 1.250000000 0000123.46 1.234500e3 0.000000E0\nstr: [   ab] [ab] [cd   ]\nwidth: [    ] [   12]\nflags: 0xff +7\nfprintf 7 2.50')" \
    --err "err 3"
