#!/bin/sh
# Spec 13.3 (Q33): a C99 standard name is declared by its header, not by a prototype.
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
safec=${SAFEC:-$root/build/safec}
tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
pass=0; fail=0
ok() { pass=$((pass+1)); echo "PASS $1"; }
bad() { fail=$((fail+1)); echo "FAIL $1: $2"; }

cat >"$tmp/std.sc" <<'SC'
unsafe fn printf(fmt: ptr u8, ...) -> i32;
const MSG: [3]u8 = [3]u8{104, 105, 10};
unsafe fn read(fd: i32, buf: ptr u8, n: u64) -> i64;
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    unsafe {
        printf(raw_ptr(MSG));
    }
    return 0;
}
SC
"$safec" --emit-c "$tmp/std.sc" "$tmp/std.c" >/dev/null 2>"$tmp/e" || { bad "lower" "$(cat "$tmp/e")"; echo "stdname tests: $pass passed, $fail failed"; exit 1; }

# printf: no prototype of its own; stdio.h is included.
if grep -q 'int32_t printf(' "$tmp/std.c"; then bad "printf has no prototype" "found a prototype for printf"; else ok "printf: no prototype emitted"; fi
if grep -q '#include <stdio.h>' "$tmp/std.c"; then ok "printf: stdio.h included"; else bad "printf: stdio.h included" "no stdio.h"; fi
# read: not a C99 name; it keeps its prototype and no header is added for it.
if grep -q 'int64_t read(' "$tmp/std.c"; then ok "read: prototype kept"; else bad "read: prototype kept" "no prototype for read"; fi
# The program compiles as C99 with no warnings.
if cc -std=c99 -Wall -Wextra -pedantic -Werror -c "$tmp/std.c" -o "$tmp/std.o" 2>"$tmp/cc"; then ok "std.c compiles as C99 with -Werror"; else bad "compile" "$(cat "$tmp/cc")"; fi

echo "stdname tests: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
