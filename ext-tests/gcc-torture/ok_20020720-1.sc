// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020720-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the #ifndef __OPTIMIZE__ branch defining link_error is kept;
// c-note: fabs comes from math.h.
use libc = cinclude("stdlib.h");
use m = cinclude("math.h");
fn link_error() -> void {
    libc.abort();
}
fn foo(x: f64) -> void {
    var p: f64 = m.fabs(x);
    var q: f64 = 0.0;
    if (p < q) {
        link_error();
    }
}
fn main() -> i32 {
    foo(1.0);
    return 0;
}
