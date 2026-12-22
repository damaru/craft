// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/ex.c
// tags: portable c89 needs-libc
// c-note: dg -std=gnu89 and dg-require-effective-target
// c-note: untyped_assembly dropped (no asm in the body). K&R
// c-note: definition normalized. foo() is called with no arguments
// c-note: in C (unspecified parameters; the values are unspecified),
// c-note: concretised to foo(0, 0). printf comes from cinclude
// c-note: stdio.h; main falls off the end in C, so return 0 added.

use io = cinclude("stdio.h");
fn foo(a: i32, b: i32) -> i32 {
    if (((a & (1 << b)) == 0)) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    io.printf("%d\n", foo(0, 0));
    return 0;
}
