// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/round.c
// tags: portable c89 needs-libc
// c-note: K&R double parameter; implicit int return type with a
// c-note: fall-off return 0, and an implicit int main.
use io = cinclude("stdio.h");
fn foo(a: f64) -> i32 {
    io.printf("%d\n", a as i32);
    return 0;
}
fn main() -> i32 {
    foo(1.6);
    foo(1.4);
    foo(-1.4);
    foo(-1.6);
    return 0;
}
