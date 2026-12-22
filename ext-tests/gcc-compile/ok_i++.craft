// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/i++.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_printf becomes printf from cinclude stdio.h.
// c-note: i = i++ is unsequenced in ISO C; it is sequenced here as
// c-note: save the old value, increment, then store the old value
// c-note: (the GCC old-value semantics). main falls off the end
// c-note: in C; a return 0 is added.

use io = cinclude("stdio.h");
fn main() -> i32 {
    var i: i32 = 2;
    var old: i32 = i;
    i += 1;
    i = old;
    io.printf("%d\n", i);
    return 0;
}
