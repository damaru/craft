// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/fnul.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_printf becomes printf from cinclude stdio.h.
// c-note: The for (i = 0;; i--) loop is sequenced as a while (true)
// c-note: loop with the decrement at the end of the body; the loop
// c-note: is infinite in C and stays so (compile-only test).

use io = cinclude("stdio.h");
fn main() -> i32 {
    var i: i32 = 0;
    var f: i32 = 0;
    while (true) {
        f = 0;
        if (((i & (i - 1)) == 0)) {
            io.printf("d");
            f = 1;
        }
        if (((i & -i) == i)) {
            io.printf("t");
            f = 1;
        }
        if (f != 0) {
            io.printf("%d\n", i);
        }
        i -= 1;
    }
}
