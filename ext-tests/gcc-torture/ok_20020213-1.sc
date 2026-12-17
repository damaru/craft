// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020213-1.c
// tags: portable c89 needs-libc
// c-note: the file-scope struct and int are var globals, so accesses are
// c-note: inside unsafe; the ternary assignment became if/else.
use libc = cinclude("stdlib.h");
struct A { a1: f32, a2: i32 }
var a: A = A { a1: 0.0, a2: 0 };
var b: i32 = 0;
fn bar(x: f32) -> i32 {
    return 2241;
}
fn foo() -> void {
    unsafe {
        a.a2 = bar(a.a1);
        if (a.a2 < b - 1) {
            a.a2 = a.a2;
        } else {
            a.a2 = b - 1;
        }
        if (a.a2 >= b - 1) {
            libc.abort();
        }
    }
}
fn main() -> i32 {
    unsafe {
        a.a1 = 1.0;
        b = 3384;
    }
    foo();
    return 0;
}
