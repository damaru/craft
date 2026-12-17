// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030401-1.c
// tags: portable c89 needs-libc
// c-note: assignment in the if condition is sequenced with a local cond;
// c-note: || short-circuiting is kept with if/else, and int truthiness
// c-note: becomes explicit ==/!= 0 comparisons; local error renamed err
// c-note: because error is a SafeC prelude name.
extern "C" {
    fn abort() diverges;
}
fn bar() -> i32 {
    return 1;
}
fn foo(x: i32) -> void {
    var err: c_uchar = 0;
    var cond: i32 = 0;
    if (x == 0) {
        cond = 1;
    } else if (bar() != 0) {
        cond = 1;
    }
    err = cond as c_uchar;
    if (err == 0) {
        bar();
    }
    if (err == 0) {
        abort();
    }
}
fn main() -> i32 {
    foo(1);
    return 0;
}
