// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020206-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: GNU statement-expression and compound literal ({ ({ bar (); }); })
// c-note: became the direct call d = bar(); field reads through the raw
// c-note: pointer are inside unsafe.
use libc = cinclude("stdlib.h");
struct A { a: c_uint, b: c_uint, c: c_uint }
fn bar() -> A {
    return A { a: 176 as c_uint, b: 52 as c_uint, c: 31 as c_uint };
}
fn baz(a: ptr A) -> void {
    unsafe {
        if ((*a).a != 176 as c_uint || (*a).b != 52 as c_uint || (*a).c != 31 as c_uint) {
            libc.abort();
        }
    }
}
fn main() -> i32 {
    var d: A = bar();
    baz((&d) as ptr A);
    libc.exit(0);
    return 0;
}
