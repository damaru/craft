#!/bin/sh
# End-to-end runtime test for std/fmt: integer and string formatting with
# width/fill/alignment, flags and radix prefixes, format_len/format_to_str,
# and the str/io printing path (String.format + io.println, fmt.write to a
# stdio Stdout and to a rw.SliceWriter).
set -u
. "$(dirname "$0")/lib.sh"
STD_USE_OUT_DIR=1 std_case ok_std_fmt "$(dirname "$0")/fixtures/ok_std_fmt.craft" \
    --exit 0 --out "$(printf '42\n-9223372036854775808\n   -42\n-42...\n__ab__\n+7\n0x0000ff\n0XFF\n     0b101\n0o5\n99\n1234')"
