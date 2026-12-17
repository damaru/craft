// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001121-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __inline__ is dropped. Reading the var global d is inside unsafe;
// c-note: the ignored foo() result in bar is kept in a wildcard local.
var d: f64 = 0.0;
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn foo() -> f64 {
    unsafe {
        return d;
    }
}
fn bar() -> i32 {
    var _u: f64 = foo();
    return 0;
}
fn main() -> i32 {
    if (bar() != 0) {
        abort();
    }
    exit(0);
    return 0;
}
