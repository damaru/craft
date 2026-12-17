// source: refs/tinycc/tests/tests2/64_macro_nesting.c
// tags: portable c89 needs-libc needs-cpp
// run: 42
// c-note: nested token-pasting CAT(A,B)(x) resolves to the variable xy.
use io = cinclude("stdio.h");

fn main() -> i32 {
    var xy: i32 = 42;
    io.printf("%d\n", xy);
    return 0;
}
