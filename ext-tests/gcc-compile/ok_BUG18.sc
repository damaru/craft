// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/BUG18.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_printf becomes printf via cinclude stdio.h.
// c-note: -2147483648 is written (0-2147483647)-1 (E313); the
// c-note: signed int casts are the i32 locals themselves. main
// c-note: falls off the end; return 0 added.
use io = cinclude("stdio.h");
fn main() -> i32 {
    var lo: i32 = (0 - 2147483647) - 1;
    if (1 < lo) {
        io.printf("true\n");
    }
    return 0;
}
