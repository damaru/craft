// source: refs/chibicc/test/stdhdr.c
// tags: portable c99 needs-libc needs-cpp
// run: OK
// c-note: The six system headers are included with cinclude; they
// c-note: declare nothing this file uses, and main is unchanged.
use io = cinclude("stdio.h");
use f1 = cinclude("float.h");
use f2 = cinclude("stdalign.h");
use f3 = cinclude("stdarg.h");
use f4 = cinclude("stdbool.h");
use f5 = cinclude("stddef.h");
use f6 = cinclude("stdnoreturn.h");
fn main() -> i32 {
    var r: c_int = io.printf("OK\n");
    return 0;
}